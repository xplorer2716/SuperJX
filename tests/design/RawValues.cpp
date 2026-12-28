// SPDX-License-Identifier: AGPL-3.0-or-later
#include "RawValues.hpp"

#include <algorithm>
#include <array>
#include <cctype>

namespace superjx::tests
{

namespace
{

/// Words and signs that the patterns need; comments and text literals give none (RQ-DSN-010).
struct Token
{
    enum class Kind
    {
        word,
        number,
        sign
    };

    Kind kind;
    std::string_view text;
    std::size_t start;
};

/// Functions of section 8 that take sizes (RQ-DSN-010).
constexpr std::array<std::string_view, 6> sizeFunctions{"withHeight",           "setLineThickness",     "drawRect",
                                                        "drawRoundedRectangle", "fillRoundedRectangle", "reduced"};
/// Families of functions of section 8 that take sizes (RQ-DSN-010).
constexpr std::array<std::string_view, 2> sizeFunctionPrefixes{"removeFrom", "withTrimmed"};
constexpr std::string_view strokeType = "PathStrokeType";
constexpr std::string_view colourType = "Colour";
constexpr std::string_view namedColours = "Colours";
constexpr std::string_view colourFactory = "from";
constexpr std::string_view scope = "::";
constexpr std::string_view constQualifier = "const";
/// Words that open a raw string when a quote follows them (RQ-DSN-010).
constexpr std::array<std::string_view, 5> rawStringPrefixes{"R", "LR", "uR", "UR", "u8R"};

/// Tells whether a character can be part of a word (RQ-DSN-010).
bool isWordCharacter(char character)
{
    return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
}

/// Tells whether a character is a decimal digit (RQ-DSN-010).
bool isDigit(char character)
{
    return std::isdigit(static_cast<unsigned char>(character)) != 0;
}

/// Place after the text that starts at a place and ends with a mark, or the end (RQ-DSN-010).
std::size_t after(std::string_view text, std::size_t place, std::string_view mark)
{
    const auto found = text.find(mark, place);
    return found == std::string_view::npos ? text.size() : found + mark.size();
}

/// Place after a quoted literal, whose opening quote is at a place (RQ-DSN-010).
std::size_t afterQuoted(std::string_view text, std::size_t place)
{
    const char quote = text[place];
    for (++place; place < text.size() && text[place] != quote && text[place] != '\n'; ++place)
        if (text[place] == '\\')
            ++place;
    return std::min(place + 1, text.size());
}

/// Place after a raw string literal, whose opening quote is at a place (RQ-DSN-010).
std::size_t afterRaw(std::string_view text, std::size_t place)
{
    const auto open = text.find('(', place);
    if (open == std::string_view::npos)
        return text.size();
    const auto end = ")" + std::string{text.substr(place + 1, open - place - 1)} + "\"";
    return after(text, open, end);
}

/// Place after a number: digits, separators, suffixes and signed exponents (RQ-DSN-010).
std::size_t afterNumber(std::string_view text, std::size_t place)
{
    const bool hexadecimal = text.substr(place).starts_with("0x") || text.substr(place).starts_with("0X");
    for (++place; place < text.size(); ++place)
    {
        const char character = text[place];
        const auto previous = std::tolower(static_cast<unsigned char>(text[place - 1]));
        const bool exponentSign = (character == '+' || character == '-') && previous == (hexadecimal ? 'p' : 'e');
        if (!isWordCharacter(character) && character != '.' && character != '\'' && !exponentSign)
            break;
    }
    return place;
}

/// Splits a source text into its words, numbers and signs (RQ-DSN-010).
std::vector<Token> tokensOf(std::string_view text)
{
    std::vector<Token> tokens;
    std::size_t place = 0;
    const auto add = [&](Token::Kind kind, std::size_t end) {
        tokens.push_back({kind, text.substr(place, end - place), place});
        place = end;
    };
    while (place < text.size())
    {
        const char character = text[place];
        const auto rest = text.substr(place);
        if (rest.starts_with("//"))
            place = after(text, place, "\n");
        else if (rest.starts_with("/*"))
            place = after(text, place + 2, "*/");
        else if (character == '"' && !tokens.empty()
                 && std::ranges::find(rawStringPrefixes, tokens.back().text) != rawStringPrefixes.end()
                 && tokens.back().start + tokens.back().text.size() == place)
            place = afterRaw(text, place);
        else if (character == '"' || character == '\'')
            place = afterQuoted(text, place);
        else if (isDigit(character) || (character == '.' && rest.size() > 1 && isDigit(rest[1])))
            add(Token::Kind::number, afterNumber(text, place));
        else if (isWordCharacter(character))
        {
            auto end = place;
            while (end < text.size() && isWordCharacter(text[end]))
                ++end;
            add(Token::Kind::word, end);
        }
        else if (std::isspace(static_cast<unsigned char>(character)) != 0)
            ++place;
        else
            add(Token::Kind::sign, place + (rest.starts_with(scope) ? scope.size() : 1));
    }
    return tokens;
}

/// Tells whether a number is zero, whatever its base and suffix (RQ-DSN-010).
bool isZero(std::string_view number)
{
    const auto base = number.size() > 1 ? std::tolower(static_cast<unsigned char>(number[1])) : 0;
    const bool hexadecimal = number.front() == '0' && base == 'x';
    if (hexadecimal || (number.front() == '0' && base == 'b'))
        number.remove_prefix(2);
    for (const char character : number)
    {
        if (character == '0' || character == '.' || character == '\'')
            continue;
        const bool digit = hexadecimal ? std::isxdigit(static_cast<unsigned char>(character)) != 0 : isDigit(character);
        return !digit; // an exponent or a suffix ends a zero
    }
    return true;
}

/// Tells whether a token is an opening or a closing bracket (RQ-DSN-010).
bool isOneOf(const Token& token, std::string_view brackets)
{
    return token.kind == Token::Kind::sign && brackets.find(token.text) != std::string_view::npos;
}

/// Looks for a number between a bracket and the one that closes it, at any depth (RQ-DSN-010).
/// Gives the place of the closing bracket if a number is found, else zero.
std::size_t closingOfRawArguments(const std::vector<Token>& tokens, std::size_t open, bool zeroAllowed)
{
    bool raw = false;
    int depth = 0;
    std::size_t place = open;
    for (; place < tokens.size(); ++place)
    {
        const auto& token = tokens[place];
        if (isOneOf(token, "([{"))
            ++depth;
        else if (isOneOf(token, ")]}") && --depth == 0)
            break;
        else if (token.kind == Token::Kind::number)
            raw = raw || !zeroAllowed || !isZero(token.text);
    }
    return raw ? std::min(place, tokens.size() - 1) : 0;
}

/// Place of the bracket that closes the one at a place, or the number of tokens (RQ-DSN-010).
std::size_t closing(const std::vector<Token>& tokens, std::size_t open)
{
    int depth = 0;
    for (std::size_t place = open; place < tokens.size(); ++place)
    {
        if (isOneOf(tokens[place], "([{"))
            ++depth;
        else if (isOneOf(tokens[place], ")]}") && --depth == 0)
            return place;
    }
    return tokens.size();
}

/// Place of the comma or semicolon that ends an initialiser written with "=", or where its statement is left (RQ-DSN-010).
std::size_t endOfAssignment(const std::vector<Token>& tokens, std::size_t place)
{
    for (; place < tokens.size() && !isOneOf(tokens[place], ",;)]}"); ++place)
        if (isOneOf(tokens[place], "([{"))
            place = closing(tokens, place);
    return std::min(place, tokens.size());
}

/// Last token of the first variable of a colour declaration that a number builds, or zero when there is none.
/// A variable is judged by its first argument, so that the parameters of a function that returns a colour, such as
/// "Colour shade (int tone = 0)", are not values (RQ-DSN-010).
std::size_t lastOfRawDeclaration(const std::vector<Token>& tokens, std::size_t place)
{
    while (place < tokens.size() && tokens[place].kind == Token::Kind::word)
    {
        if (tokens[place].text == constQualifier)
        {
            ++place;
            continue;
        }
        auto next = place + 1;
        if (next >= tokens.size())
            break;
        if (isOneOf(tokens[next], "({"))
        {
            const auto last = closing(tokens, next);
            if (next + 1 < tokens.size() && tokens[next + 1].kind == Token::Kind::number)
                return std::min(last, tokens.size() - 1);
            next = last + 1;
        }
        else if (isOneOf(tokens[next], "="))
            next = endOfAssignment(tokens, next + 1);
        if (next >= tokens.size() || !isOneOf(tokens[next], ","))
            break;
        place = next + 1;
    }
    return 0;
}

/// Last token of the raw value that starts at a word, or zero when there is none (RQ-DSN-010).
std::size_t lastOfRawValue(const std::vector<Token>& tokens, std::size_t place)
{
    const auto word = tokens[place].text;
    const auto isAt = [&tokens](std::size_t at, std::string_view text) {
        return at < tokens.size() && tokens[at].text == text;
    };
    if (word == namedColours)
        return isAt(place + 1, scope) ? std::min(place + 2, tokens.size() - 1) : 0;
    if (word == colourType && isAt(place + 1, scope))
        return place + 2 < tokens.size() && tokens[place + 2].text.starts_with(colourFactory) ? place + 2 : 0;

    const bool isType = word == colourType || word == strokeType;
    const bool isFunction = std::ranges::find(sizeFunctions, word) != sizeFunctions.end()
                            || std::ranges::any_of(sizeFunctionPrefixes,
                                                   [word](std::string_view prefix) { return word.starts_with(prefix); });
    if (!isType && !isFunction)
        return 0;
    auto open = place + 1;
    // A type may be followed by the name of the variable that it builds
    if (isType && open < tokens.size() && tokens[open].kind == Token::Kind::word)
    {
        if (word == colourType)
            return lastOfRawDeclaration(tokens, open);
        ++open;
    }
    if (!isAt(open, "(") && !(isType && isAt(open, "{")))
        return 0;
    // A colour is raw whatever its number is, a size only if it is not zero
    return closingOfRawArguments(tokens, open, word != colourType);
}

/// Text on one line, with one space in place of each run of blanks (RQ-DSN-010).
std::string onOneLine(std::string_view text)
{
    std::string line;
    for (const char character : text)
    {
        if (std::isspace(static_cast<unsigned char>(character)) == 0)
            line += character;
        else if (!line.empty() && line.back() != ' ')
            line += ' ';
    }
    return line;
}

} // namespace

// RQ-DSN-010, DEC-DSN-006
std::vector<std::string> rawVisualValues(std::string_view path, std::string_view text)
{
    const auto tokens = tokensOf(text);
    std::vector<std::string> reports;
    for (std::size_t place = 0; place < tokens.size(); ++place)
    {
        if (tokens[place].kind != Token::Kind::word)
            continue;
        const auto last = lastOfRawValue(tokens, place);
        if (last == 0)
            continue;
        auto first = place;
        while (first >= 2 && tokens[first - 1].text == scope && tokens[first - 2].kind == Token::Kind::word)
            first -= 2;
        const auto start = tokens[first].start;
        const auto end = tokens[last].start + tokens[last].text.size();
        const auto line = 1 + std::ranges::count(text.substr(0, tokens[place].start), '\n');
        reports.push_back(std::string{path} + ":" + std::to_string(line) + ": " + onOneLine(text.substr(start, end - start)));
    }
    return reports;
}

} // namespace superjx::tests
