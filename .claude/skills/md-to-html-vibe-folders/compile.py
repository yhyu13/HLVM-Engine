#!/usr/bin/env python3
"""
md-to-html-vibe-folders — compile Markdown folder trees into a self-contained HTML site.

Usage:
    python3 compile.py <folder>                     # one folder
    python3 compile.py --recursive <root>            # every immediate subfolder
    python3 compile.py --recursive --root-index <root>  # plus top-level index.html

Design (see ../SKILL.md):
    Red (#dc2626) = sections (H1/H3), keyword labels (X:), active TOC, link hover
    Blue (#2563eb) = sub-sections (H2), links, summary border, h3 TOC dots
    Black/white    = body text, code blocks, tables, blockquotes
"""

import argparse
import html
import os
import re
import sys

import markdown


# ---------------------------------------------------------------------------
# Markdown pre-processing
# ---------------------------------------------------------------------------

def collect_toc(body_html):
    """Return [(level, text, id), ...] for every <h1>/<h2>/<h3>."""
    headings = []
    for m in re.finditer(r"<(h[1-3])([^>]*)>(.*?)</\1>", body_html, flags=re.DOTALL):
        tag, attrs, inner = m.group(1), m.group(2), m.group(3)
        text = re.sub(r"<[^>]+>", "", inner).strip()
        id_m = re.search(r'id="([^"]+)"', attrs)
        hid = id_m.group(1) if id_m else re.sub(r"[^a-z0-9]+", "-", text.lower()).strip("-")
        headings.append((int(tag[1]), text, hid))
    return headings


def mark_keyword_strong(body_html):
    """Add .kw class to <strong> tags whose text ends with ':' (e.g. 'Prerequisites:')."""
    return re.sub(
        r"<strong>(\s*[A-Za-z][^<]*?:)\s*</strong>",
        r'<strong class="kw">\1</strong>',
        body_html,
    )


# Lines/patterns that look like metadata rather than real prose
METADATA_PREFIXES = (
    "session id", "created:", "updated:", "modified:", "date:", "author:",
    "tags:", "status:", "version:", "id:", "uuid:", "type:",
)

# Words too generic to be useful as "key terms"
KEYWORD_BLACKLIST = {
    "a", "an", "the", "and", "or", "but", "in", "on", "at", "to", "for",
    "of", "with", "by", "from", "as", "is", "it", "be", "this", "that",
    "key", "note", "warning", "todo", "fixme", "xxx", "tip", "info",
    "see", "also", "use", "used", "using", "one", "two", "three",
    "yes", "no", "all", "any", "some", "more", "less", "very", "just",
    "do", "not", "can", "may", "must", "should", "will", "would", "could",
    "enable", "disable", "true", "false", "on", "off", "error", "errors",
    "value", "values", "type", "types", "name", "names", "data", "info",
}


def extract_summary(md_text, max_chars=320):
    """Find the first real prose paragraph (skip code, tables, shell, metadata)."""
    in_code = False
    para_lines = []
    for raw in md_text.split("\n"):
        line = raw.rstrip()
        stripped = line.strip()

        if stripped.startswith("```") or stripped.startswith("~~~"):
            in_code = not in_code
            if para_lines:
                break
            continue
        if in_code:
            continue
        if not stripped:
            if para_lines:
                break
            continue
        if stripped.startswith(("#", "|", ">", "!", "<", "---", "- ", "* ", "+ ", "[", "]")):
            if para_lines:
                break
            continue
        if re.match(r"^[\$#>]|^[/\.]\S|^[A-Z_]+=\S", stripped):
            if para_lines:
                break
            continue
        if re.search(r"^\s*(def |class |import |from |function |var |let |const |#include|//|\{|\})", stripped):
            if para_lines:
                break
            continue

        clean = re.sub(r"`[^`]*`", "", stripped)
        clean = re.sub(r"\*\*([^*]+)\*\*", r"\1", clean)
        clean = re.sub(r"\*([^*]+)\*", r"\1", clean)
        clean = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", clean)
        clean = clean.strip()

        if len(clean) < 30:
            continue
        if clean.lower().startswith(METADATA_PREFIXES):
            continue
        if re.match(r"^[A-Z][a-zA-Z\s]+:\s*$", clean):
            continue

        para_lines.append(clean)
        joined = " ".join(para_lines)
        if len(joined) >= max_chars:
            return joined[:max_chars].rsplit(" ", 1)[0] + "…"
    return " ".join(para_lines)[:max_chars]


def extract_keywords(body_html, max_items=30):
    """Collect unique <strong> contents as key terms, skipping short/generic words."""
    found = []
    seen = set()
    for m in re.finditer(r"<strong(?:\s+class=\"kw\")?>([^<]+)</strong>", body_html):
        kw = m.group(1).strip()
        kw = re.sub(r"\s+", " ", kw)
        if not kw or len(kw) < 3 or len(kw) > 50:
            continue
        if kw.endswith(":") or kw.startswith(("**", "/", "#", "http", "`")):
            continue
        kw = kw.lstrip(".,;:!?()[]{}\"'")
        if not kw:
            continue
        low = kw.lower()
        if low in KEYWORD_BLACKLIST or low in seen:
            continue
        seen.add(low)
        found.append(kw)
        if len(found) >= max_items:
            break
    return found


# ---------------------------------------------------------------------------
# HTML templates
# ---------------------------------------------------------------------------

INDEX_TEMPLATE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>{title}</title>
<style>
body {{ font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial, sans-serif;
       margin: 0; color: #1f2937; }}
body::before {{ content: ""; display: block; height: 3px;
                background: linear-gradient(90deg, #dc2626, #2563eb); }}
header {{ background: #1f2937; color: #fff; padding: 14px 24px;
          border-bottom: 3px solid #dc2626; }}
header h1 {{ margin: 0; font-size: 18px; }}
header .crumb {{ font-size: 12px; opacity: 0.75; }}
header .crumb a {{ color: #93c5fd; text-decoration: none; }}
header .crumb a:hover {{ text-decoration: underline; }}
.layout {{ display: grid; grid-template-columns: 260px 1fr; gap: 0; max-width: 1200px; margin: 0 auto; }}
nav.toc {{ border-right: 1px solid #e5e7eb; padding: 20px; font-size: 14px; position: sticky; top: 0;
          max-height: 100vh; overflow-y: auto; box-sizing: border-box; background: #fafafa; }}
nav.toc h2 {{ font-size: 13px; text-transform: uppercase; color: #6b7280; margin: 0 0 12px;
              letter-spacing: 0.5px; font-weight: 700; }}
nav.toc ul {{ list-style: none; padding: 0; margin: 0; }}
nav.toc li {{ padding: 4px 0; position: relative; padding-left: 14px; }}
nav.toc li::before {{ content: ""; position: absolute; left: 0; top: 50%;
                      transform: translateY(-50%); width: 6px; height: 6px;
                      border-radius: 50%; background: #dc2626; opacity: 0.55; }}
nav.toc a {{ color: #2563eb; text-decoration: none; }}
nav.toc a:hover {{ color: #dc2626; text-decoration: underline; }}
nav.toc .lvl2 {{ padding-left: 28px; }}
nav.toc .lvl3 {{ padding-left: 42px; font-size: 13px; }}
nav.toc .lvl3::before {{ width: 5px; height: 5px; background: #2563eb; opacity: 0.5; }}
.legend {{ margin-top: 18px; padding: 10px; background: #fff;
           border: 1px solid #e5e7eb; border-radius: 6px; font-size: 12px; }}
.legend h2 {{ font-size: 11px !important; margin: 0 0 6px !important; }}
.legend div {{ display: flex; align-items: center; gap: 6px; padding: 2px 0; }}
.legend span.swatch {{ display: inline-block; width: 12px; height: 12px;
                       border-radius: 3px; flex-shrink: 0; }}
main {{ padding: 24px 36px; line-height: 1.6; }}
ul.files {{ list-style: none; padding-left: 0; }}
ul.files li {{ padding: 6px 0; border-bottom: 1px solid #e5e7eb; }}
ul.files a {{ color: #2563eb; text-decoration: none; font-weight: 500; }}
ul.files a:hover {{ color: #dc2626; text-decoration: underline; }}
.size {{ color: #6b7280; font-size: 0.85em; margin-left: 8px; }}
.dir {{ font-weight: 600; color: #1f2937; }}
@media (max-width: 900px) {{
  .layout {{ grid-template-columns: 1fr; }}
  nav.toc {{ position: static; max-height: none; border-right: 0;
             border-bottom: 1px solid #e5e7eb; }}
}}
@media print {{
  nav.toc, .legend {{ display: none; }}
  .layout {{ grid-template-columns: 1fr; }}
  body::before {{ display: none; }}
  header {{ background: #fff; color: #000; border-bottom: 1px solid #000; }}
}}
</style>
</head>
<body>
<header>
  <div class="crumb">{breadcrumb}</div>
  <h1>📁 {title}</h1>
</header>
<div class="layout">
  <nav class="toc">
    <h2>Navigation</h2>
    <ul>
      <li><a href="#files">Files in this folder</a></li>
      <li><a href="{root_link}">↑ Parent</a></li>
    </ul>
    <div class="legend">
      <h2>Color Legend</h2>
      <div><span class="swatch" style="background:#dc2626;"></span> Red = Section / Keyword</div>
      <div><span class="swatch" style="background:#2563eb;"></span> Blue = Sub-section / Link</div>
      <div><span class="swatch" style="background:#1f2937;"></span> Black = Body</div>
    </div>
  </nav>
  <main>
    <h2 id="files" style="color:#dc2626; padding-bottom:4px; border-bottom:1px solid #e5e7eb;">Files</h2>
    <ul class="files">
{items}
    </ul>
  </main>
</div>
</body>
</html>
"""

PAGE_TEMPLATE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>{title}</title>
<style>
body {{ font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial, sans-serif;
       margin: 0; color: #1f2937; }}
body::before {{ content: ""; display: block; height: 3px;
                background: linear-gradient(90deg, #dc2626, #2563eb); }}
header {{ background: #1f2937; color: #fff; padding: 14px 24px;
          border-bottom: 3px solid #dc2626; }}
header h1 {{ margin: 0; font-size: 18px; }}
header .crumb {{ font-size: 12px; opacity: 0.75; }}
header .crumb a {{ color: #93c5fd; text-decoration: none; }}
header .crumb a:hover {{ text-decoration: underline; }}
.layout {{ display: grid; grid-template-columns: 260px 1fr; gap: 0; max-width: 1200px; margin: 0 auto; }}
nav.toc {{ border-right: 1px solid #e5e7eb; padding: 20px; font-size: 14px; position: sticky; top: 0;
          max-height: 100vh; overflow-y: auto; box-sizing: border-box; background: #fafafa; }}
nav.toc h2 {{ font-size: 13px; text-transform: uppercase; color: #6b7280; margin: 0 0 12px;
              letter-spacing: 0.5px; font-weight: 700; }}
nav.toc ul {{ list-style: none; padding: 0; margin: 0; }}
nav.toc li {{ padding: 4px 0; position: relative; padding-left: 14px;
              transition: background 0.15s; }}
nav.toc li::before {{ content: ""; position: absolute; left: 0; top: 50%;
                      transform: translateY(-50%); width: 6px; height: 6px;
                      border-radius: 50%; background: #dc2626; opacity: 0.55; }}
nav.toc li:hover {{ background: #fef2f2; }}
nav.toc li:hover::before {{ opacity: 1; transform: translateY(-50%) scale(1.4); }}
nav.toc li.active {{ background: #fef2f2; }}
nav.toc li.active::before {{ background: #dc2626; opacity: 1; transform: translateY(-50%) scale(1.4); }}
nav.toc li.active a {{ color: #dc2626; font-weight: 600; }}
nav.toc a {{ color: #2563eb; text-decoration: none; }}
nav.toc a:hover {{ color: #dc2626; text-decoration: underline; }}
nav.toc .lvl2 {{ padding-left: 28px; }}
nav.toc .lvl3 {{ padding-left: 42px; font-size: 13px; }}
nav.toc .lvl3::before {{ width: 5px; height: 5px; background: #2563eb; opacity: 0.5; }}
nav.toc .empty {{ color: #9ca3af; font-style: italic; }}
.legend {{ margin-top: 18px; padding: 10px; background: #fff;
           border: 1px solid #e5e7eb; border-radius: 6px; font-size: 12px; }}
.legend h2 {{ font-size: 11px !important; margin: 0 0 6px !important; }}
.legend div {{ display: flex; align-items: center; gap: 6px; padding: 2px 0; }}
.legend span.swatch {{ display: inline-block; width: 12px; height: 12px;
                       border-radius: 3px; flex-shrink: 0; }}
.keywords {{ margin-top: 14px; padding: 10px; background: #fff;
             border: 1px solid #e5e7eb; border-radius: 6px; font-size: 12px; }}
.keywords h2 {{ font-size: 11px !important; margin: 0 0 6px !important; }}
.keywords ul {{ padding-left: 14px; margin: 0; }}
.keywords li {{ padding: 1px 0 !important; padding-left: 0 !important;
                border: 0 !important; background: none !important; }}
.keywords li::before {{ display: none !important; }}
.keywords a {{ color: #1f2937 !important; font-size: 12px; }}
.keywords a:hover {{ color: #dc2626 !important; text-decoration: underline; }}
main {{ padding: 24px 36px; line-height: 1.6; max-width: 900px; }}
main h1, main h2, main h3 {{ scroll-margin-top: 16px; }}
main h1 {{ color: #dc2626; border-bottom: 2px solid #dc2626; padding-bottom: 6px; }}
main h2 {{ color: #2563eb; border-bottom: 1px solid #e5e7eb; padding-bottom: 4px;
          margin-top: 32px; padding-left: 10px; border-left: 4px solid #2563eb; }}
main h3 {{ color: #dc2626; margin-top: 24px; padding-left: 8px;
          border-left: 3px solid #dc2626; }}
main a {{ color: #2563eb; text-decoration: none; }}
main a:hover {{ color: #dc2626; text-decoration: underline; }}
main pre {{ background: #ffffff; color: #1f2937; padding: 16px; border-radius: 6px;
            overflow-x: auto; font: 13px/1.5 Menlo, Consolas, monospace;
            border: 1px solid #e5e7eb; }}
main code {{ background: #f3f4f6; color: #1f2937; padding: 2px 5px; border-radius: 3px;
             font: 13px Menlo, Consolas, monospace; }}
main pre code {{ background: transparent; color: inherit; padding: 0; }}
main table {{ border-collapse: collapse; }}
main th, main td {{ border: 1px solid #e5e7eb; padding: 6px 12px; }}
main th {{ background: #f3f4f6; }}
main blockquote {{ border-left: 4px solid #d1d5db; margin: 16px 0; padding: 8px 16px;
                   color: #4b5563; }}
main hr {{ border: 0; border-top: 1px solid #e5e7eb; margin: 24px 0; }}
main strong.kw {{ color: #dc2626; font-weight: 700; }}
.summary {{ background: #eff6ff; border-left: 4px solid #2563eb; padding: 12px 16px;
            margin: 16px 0 24px; border-radius: 4px; color: #1e3a8a; font-size: 14px;
            line-height: 1.5; }}
.summary::before {{ content: "📝 Summary"; display: block; font-weight: 700;
                    color: #2563eb; font-size: 11px; text-transform: uppercase;
                    letter-spacing: 0.5px; margin-bottom: 4px; }}
.back {{ display: inline-block; margin-bottom: 16px; font-size: 0.9em; color: #2563eb;
         text-decoration: none; }}
.back:hover {{ color: #dc2626; text-decoration: underline; }}
#topBtn {{ position: fixed; bottom: 24px; right: 24px; z-index: 100;
          background: #dc2626; color: #fff; border: 0; border-radius: 50%;
          width: 44px; height: 44px; font-size: 18px; cursor: pointer;
          box-shadow: 0 2px 6px rgba(0,0,0,0.2); opacity: 0;
          transition: opacity 0.2s; pointer-events: none; }}
#topBtn.show {{ opacity: 1; pointer-events: auto; }}
#topBtn:hover {{ background: #b91c1c; }}
@media (max-width: 900px) {{
  .layout {{ grid-template-columns: 1fr; }}
  nav.toc {{ position: static; max-height: none; border-right: 0;
             border-bottom: 1px solid #e5e7eb; }}
  main {{ padding: 16px 20px; }}
}}
@media print {{
  nav.toc, .legend, .keywords, #topBtn {{ display: none; }}
  .layout {{ grid-template-columns: 1fr; }}
  body::before {{ display: none; }}
  header {{ background: #fff; color: #000; border-bottom: 1px solid #000; }}
  main h1, main h2, main h3 {{ color: #000; border-color: #000; }}
}}
</style>
<script>
(function() {{
  const links = document.querySelectorAll('nav.toc a[href^="#"]');
  const map = new Map();
  links.forEach(a => {{
    const id = a.getAttribute('href').slice(1);
    const li = a.parentElement;
    map.set(id, li);
  }});
  const targets = Array.from(map.keys()).map(id => document.getElementById(id)).filter(Boolean);
  function activate() {{
    if (!targets.length) return;
    const scrollY = window.scrollY + 80;
    let current = null;
    for (const t of targets) {{
      if (t.offsetTop <= scrollY) current = t;
      else break;
    }}
    links.forEach(a => a.parentElement.classList.remove('active'));
    if (current) {{
      const li = map.get(current.id);
      if (li) li.classList.add('active');
    }}
  }}
  window.addEventListener('scroll', activate, {{ passive: true }});
  activate();

  const btn = document.getElementById('topBtn');
  if (btn) {{
    window.addEventListener('scroll', () => {{
      btn.classList.toggle('show', window.scrollY > 400);
    }}, {{ passive: true }});
    btn.addEventListener('click', () => window.scrollTo({{ top: 0, behavior: 'smooth' }}));
  }}
}})();
</script>
</head>
<body>
<header>
  <div class="crumb">{breadcrumb}</div>
  <h1>📄 {title}</h1>
</header>
<div class="layout">
  <nav class="toc">
    <h2>On this page</h2>
    <ul>
{toc_items}
    </ul>
    <div class="legend">
      <h2>Color Legend</h2>
      <div><span class="swatch" style="background:#dc2626;"></span> Red = Section / Keyword</div>
      <div><span class="swatch" style="background:#2563eb;"></span> Blue = Sub-section / Link</div>
      <div><span class="swatch" style="background:#1f2937;"></span> Black = Body</div>
    </div>
{keywords_box}
  </nav>
  <main>
    <a class="back" href="index.html">&larr; Back to {folder} index</a>
{summary}
{body}
  </main>
</div>
<button id="topBtn" title="Back to top">↑</button>
</body>
</html>
"""


# ---------------------------------------------------------------------------
# Compile a single folder
# ---------------------------------------------------------------------------

def compile_folder(folder, parent_label=None, parent_link=None):
    """Generate index.html + per-md .html files inside `folder`."""
    folder_name = os.path.basename(os.path.abspath(folder)) or folder
    if parent_label is None:
        parent_label = html.escape(folder_name) + "/"
    if parent_link is None:
        parent_link = "../index.html"

    # Wipe any existing HTML in this folder (we own it)
    for f in os.listdir(folder):
        if f.endswith(".html"):
            os.remove(os.path.join(folder, f))

    # Build file listing
    items = []
    for name in sorted(os.listdir(folder)):
        path = os.path.join(folder, name)
        if name.startswith(".") or name == "index.html":
            continue
        if os.path.isdir(path):
            items.append(f'<li><span class="dir">📁 {html.escape(name)}/</span></li>')
        else:
            size = os.path.getsize(path)
            if name.endswith(".md"):
                link = html.escape(name[:-3] + ".html")
                items.append(
                    f'<li>📄 <a href="{link}">{html.escape(name)}</a>'
                    f'<span class="size">{size:,} bytes</span></li>'
                )
            else:
                items.append(
                    f'<li>📄 {html.escape(name)}'
                    f'<span class="size">{size:,} bytes</span></li>'
                )

    # Build breadcrumb for index
    if parent_link and parent_label:
        breadcrumb = f'<a href="{parent_link}">{parent_label}</a>'
    else:
        breadcrumb = html.escape(folder_name) + "/"

    index_html = INDEX_TEMPLATE.format(
        title=html.escape(folder_name),
        items="\n      ".join(items),
        breadcrumb=breadcrumb,
        root_link=parent_link or "#",
    )
    with open(os.path.join(folder, "index.html"), "w", encoding="utf-8") as f:
        f.write(index_html)

    # Convert each .md
    converted = 0
    for name in sorted(os.listdir(folder)):
        if not name.endswith(".md"):
            continue
        path = os.path.join(folder, name)
        with open(path, "r", encoding="utf-8") as f:
            md_content = f.read()

        body = markdown.markdown(md_content, extensions=["fenced_code", "tables", "toc"])
        body = mark_keyword_strong(body)
        headings = collect_toc(body)

        if headings:
            toc_lines = []
            for lvl, text, hid in headings:
                cls = f" lvl{lvl}" if lvl > 1 else ""
                toc_lines.append(f'<li class="{cls.strip()}"><a href="#{hid}">{text}</a></li>')
            toc_items = "\n      ".join(toc_lines)
        else:
            toc_items = '      <li class="empty">(no headings)</li>'

        summary = extract_summary(md_content)
        summary_html = f'<div class="summary">{html.escape(summary)}</div>' if summary else ""

        keywords = extract_keywords(body)
        if keywords:
            kw_items = "\n      ".join(f"<li>{html.escape(k)}</li>" for k in keywords)
            keywords_box = (
                '<div class="keywords">\n'
                "      <h2>Key Terms</h2>\n"
                "      <ul>\n"
                f"      {kw_items}\n"
                "      </ul>\n"
                "    </div>"
            )
        else:
            keywords_box = ""

        # Breadcrumb for this page
        bc_parts = []
        if parent_link and parent_label:
            bc_parts.append(f'<a href="{parent_link}">{parent_label}</a>')
        bc_parts.append(f'<a href="index.html">{html.escape(folder_name)}</a>')
        bc_parts.append(html.escape(name))
        page_breadcrumb = " / ".join(bc_parts)

        page_html = PAGE_TEMPLATE.format(
            title=html.escape(name),
            folder=html.escape(folder_name),
            filename=html.escape(name),
            breadcrumb=page_breadcrumb,
            body=body,
            toc_items=toc_items,
            summary=summary_html,
            keywords_box=keywords_box,
        )
        out_path = os.path.join(folder, name[:-3] + ".html")
        with open(out_path, "w", encoding="utf-8") as f:
            f.write(page_html)
        converted += 1

    return converted


# ---------------------------------------------------------------------------
# Top-level index (--root-index)
# ---------------------------------------------------------------------------

def build_root_index(root, folders):
    """Create <root>/index.html listing every compiled folder."""
    items = []
    for folder_name, md_count in folders:
        items.append(
            f'<li>📁 <a href="{html.escape(folder_name)}/index.html">'
            f'{html.escape(folder_name)}/</a>'
            f'<span class="size">{md_count} markdown files</span></li>'
        )
    html_out = INDEX_TEMPLATE.format(
        title=html.escape(os.path.basename(os.path.abspath(root)) or root),
        items="\n      ".join(items),
        breadcrumb=html.escape(os.path.basename(os.path.abspath(root)) or root),
        root_link="#",
    )
    out_path = os.path.join(root, "index.html")
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(html_out)
    return out_path


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def main():
    p = argparse.ArgumentParser(
        description="Compile Markdown folders into a self-contained HTML site."
    )
    p.add_argument("folder", help="Folder to compile (or root when --recursive)")
    p.add_argument(
        "--recursive",
        action="store_true",
        help="Compile every immediate subfolder of the given folder",
    )
    p.add_argument(
        "--root-index",
        action="store_true",
        help="With --recursive, also generate a top-level index.html",
    )
    args = p.parse_args()

    root = os.path.abspath(args.folder)
    if not os.path.isdir(root):
        print(f"Error: {root} is not a directory", file=sys.stderr)
        return 1

    folders = []
    if args.recursive:
        parent_label = html.escape(os.path.basename(root)) + "/"
        parent_link = "./index.html" if args.root_index else "../"
        for entry in sorted(os.listdir(root)):
            full = os.path.join(root, entry)
            if entry.startswith("."):
                continue
            if not os.path.isdir(full):
                continue
            md_count = compile_folder(full, parent_label=parent_label, parent_link=parent_link)
            folders.append((entry, md_count))
            print(f"  ✓ {entry}/  ({md_count} .md files)")
        if args.root_index:
            idx = build_root_index(root, folders)
            print(f"  ✓ root index: {idx}")
    else:
        md_count = compile_folder(root)
        print(f"  ✓ {os.path.basename(root)}/  ({md_count} .md files)")

    return 0


if __name__ == "__main__":
    sys.exit(main())