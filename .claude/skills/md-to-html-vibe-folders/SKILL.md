---
name: md-to-html-vibe-folders
description: Compile a tree of folders containing Markdown files into a self-contained, navigable HTML site (one index.html per folder + one .html per .md file). Each page has a sticky sidebar with auto-generated TOC, color legend, key-terms index, and an auto-extracted summary box. Pages include scroll-spy active highlighting and a back-to-top button. Code blocks stay black/white; sections (H1/H3) are red, sub-sections (H2) and links are blue. Use when the user asks to "compile folders to HTML", "make a browsable HTML version of these docs", or wants the Vibe_Coding-style HTML layout.
---

# md-to-html-vibe-folders

Compiles folder trees of `.md` files into a self-contained, single-page-app-style HTML site.
Each folder gets an `index.html` listing its files; every `.md` becomes a sibling `.html` page with:

- **Sticky sidebar TOC** — auto-extracted from h1/h2/h3, anchor-linked, scroll-spy active highlight
- **Color legend** — swatches explaining red/blue/black meaning
- **Key Terms index** — first 30 unique `<strong>` items in the document
- **Summary box** — auto-extracted first prose paragraph (skips code blocks, tables, shell, metadata lines)
- **Selective red keyword labels** — `<strong>X:</strong>` patterns render in red bold
- **Back-to-top button** — appears after 400px scroll, smooth-scrolls up
- **Print styles** — sidebar hidden when printing
- **Responsive** — sidebar collapses to top banner below 900px

Color rules (kept simple per design feedback):
- 🔴 Red `#dc2626`: H1, H3, top accent bar, header bottom border, keyword labels (`X:`), active TOC, link hover
- 🔵 Blue `#2563eb`: H2, links, summary box border, h3 TOC dots
- ⚫ Black/white `#1f2937` / `#fafafa` / `#f3f4f6`: everything else (body, code blocks, tables, blockquotes)

## When to use

- The user asks to compile a folder tree of Markdown into HTML
- The user references the `Vibe_Coding/` layout, or wants sidebar-TOC + color-coded sections
- The user wants simple self-contained HTML with no JS frameworks

## When NOT to use

- The user wants a real static-site generator (use MkDocs / Docusaurus / Hugo instead)
- The user wants dark mode, syntax highlighting, or any external dependency
- The folder has no `.md` files (the script degrades gracefully — only `index.html` is generated)

## Usage

```bash
# Single folder
python3 .claude/skills/md-to-html-vibe-folders/compile.py <folder>

# Recursive — every immediate subfolder of root
python3 .claude/skills/md-to-html-vibe-folders/compile.py --recursive <root>

# With a top-level index linking all folders
python3 .claude/skills/md-to-html-vibe-folders/compile.py --recursive --root-index <root>
```

The script:
1. Walks each target folder
2. Generates/replaces `index.html` (file listing)
3. For every `*.md`, writes a sibling `*.html` with TOC, summary, keywords, legend
4. Uses Python's `markdown` library with `fenced_code`, `tables`, `toc` extensions
5. Marks `<strong>X:</strong>` patterns as `.kw` for red rendering
6. Extracts the first prose paragraph (skipping code/tables/shell/metadata) as a summary
7. Collects up to 30 unique `<strong>` contents as key terms

## Files

- `SKILL.md` — this file
- `compile.py` — the standalone Python script (no external assets required, only the `markdown` PyPI package)

## Dependencies

```bash
pip install markdown
```

## Design history

This skill was designed through several iterations on `Vibe_Coding/1_CodingStyle/`:
1. Started minimal (TOC + body)
2. Switched to SPA layout (sticky sidebar) per user request
3. Added red/blue accents → too many highlights → reduced to essentials
4. Added more red (H3, TOC dots) + scroll-spy
5. Added selective `<strong>X:</strong>` red labels
6. Added color legend, summary box, key-terms index
7. Self-critique round: print styles, back-to-top, responsive, metadata skip, keyword blacklist