# Origin of this copy

- **Project**: XplorerEditor, editor of the Oberheim Xpander, by the author of SuperJX
- **Address**: https://github.com/xplorer2716/XplorerEditor
- **Branch and commit**: `dev`, `33453275d16507625d5aa4601765d6805b7a2687` (2026-10-10)
- **Licence**: AGPL-3.0, same as SuperJX (see `LICENSE`). The 16-segment character table (`juce/tools/vendor/`, and
  `GeneratedSegmentFont.inc` made from it) is by David Madison, MIT licence: keep its notice.

## Copy rule

- The files are copied without change, at the paths they have in the repository. Never edit them here.
- They are a reference, not a part of SuperJX: the SuperJX build must not compile them.
- Code reused in SuperJX is adapted to the namespaces of SuperJX (see `agnos-process/project-rules.md`).
- To update the copy: replace the files with those of a newer commit, change the commit above, rebuild the index.

## Excluded parts

- **User interface of the Xpander**: modulation matrix, piano keyboard, panel background, block palette, page
  selectors, shortcut and dialog icons, with their decisions and tests. The vacuum fluorescent display is kept.
- **Xpander data**: generated tables of controls, parameter names and labels.
- **Project management**: plans (except those of the display), contribution rules, traceability snapshot.
- **Build and delivery**: continuous integration, packaging, component inventory, icons, images and fonts.
- **Former version**: everything that comes from the .NET program.
