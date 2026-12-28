// Draws each Mermaid block of the document in Chromium, and names those that Mermaid refuses (RQ-DOC-008, DEC-DOC-001).
// It needs Playwright, given by the environment. A folder as second argument receives the pictures.
const { readFileSync } = require("node:fs");
const { join } = require("node:path");
const { chromium } = require("playwright");

const library = join(__dirname, "../node_modules/mermaid/dist/mermaid.min.js");
const [, , documentPath, pictures] = process.argv;
const text = readFileSync(documentPath, "utf8");
const blocks = [...text.matchAll(/^```mermaid\n([\s\S]*?)^```$/gm)].map((found) => ({
    code: found[1],
    line: text.slice(0, found.index).split("\n").length,
}));

(async () => {
    const browser = await chromium.launch();
    const page = await browser.newPage({ viewport: { width: 1400, height: 1000 } });
    await page.setContent("<body style='background:white;margin:8px'></body>");
    await page.addScriptTag({ path: library });
    let faults = 0;
    for (const [index, block] of blocks.entries()) {
        const fault = await page.evaluate(async ([name, code]) => {
            document.body.innerHTML = "";
            mermaid.initialize({ startOnLoad: false });
            try {
                document.body.innerHTML = (await mermaid.render(name, code)).svg;
                return "";
            } catch (error) {
                return String(error);
            }
        }, [`block${index}`, block.code]);
        if (fault) {
            faults += 1;
            console.error(`line ${block.line}: ${fault}`);
        } else if (pictures) await page.locator("svg").first().screenshot({ path: join(pictures, `block${index + 1}.png`) });
    }
    await browser.close();
    console.log(`${blocks.length} Mermaid blocks, ${faults} refused`);
    process.exit(faults ? 1 : 0);
})();
