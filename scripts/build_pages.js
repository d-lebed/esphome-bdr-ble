#!/usr/bin/env node
"use strict";

/**
 * Static multi-language GitHub Pages builder for esphome-bdr-ble.
 *
 * Reads docs/ and outputs a complete static site to _site/ (or argv[2]):
 *   - _site/index.html & _site/configurator.html           (English / x-default)
 *   - _site/<lang>/index.html & _site/<lang>/configurator.html (27 localized builds)
 *   - _site/sitemap.xml & _site/sitemap.txt                (all 56 URLs: XML with xhtml:link hreflang + plain text)
 *   - shared static assets (.nojekyll, robots.txt, obd_catalog.js, i18n/*, PROTOCOL_SPECIFICATION.md)
 *
 * Zero external dependencies — runs on plain Node.js >= 18.
 */

const fs = require("fs");
const path = require("path");
const vm = require("vm");

const SITE_ORIGIN = "https://d-lebed.github.io/esphome-bdr-ble";
const ROOT_DIR = path.resolve(__dirname, "..");
const DOCS_DIR = path.join(ROOT_DIR, "docs");
const OUT_DIR = path.resolve(process.argv[2] || path.join(ROOT_DIR, "_site"));

function escapeAttr(str) {
  return String(str)
    .replace(/&/g, "&amp;")
    .replace(/"/g, "&quot;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;");
}

function escapeText(str) {
  return String(str)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;");
}

function stripHtml(html) {
  return String(html || "")
    .replace(/<[^>]+>/g, " ")
    .replace(/&amp;/g, "&")
    .replace(/&lt;/g, "<")
    .replace(/&gt;/g, ">")
    .replace(/&quot;/g, '"')
    .replace(/&#39;/g, "'")
    .replace(/&nbsp;/g, " ")
    .replace(/\s+/g, " ")
    .trim();
}

function loadI18nContext() {
  const ctx = { window: {} };
  const i18nDir = path.join(DOCS_DIR, "i18n");
  vm.runInNewContext(fs.readFileSync(path.join(i18nDir, "lang_picker.js"), "utf8"), ctx);
  vm.runInNewContext(fs.readFileSync(path.join(i18nDir, "index_i18n.js"), "utf8"), ctx);
  vm.runInNewContext(fs.readFileSync(path.join(i18nDir, "configurator_ui_i18n.js"), "utf8"), ctx);

  for (const file of fs.readdirSync(i18nDir).sort()) {
    if (/^docs_[a-z]{2}\.js$/.test(file)) {
      vm.runInNewContext(fs.readFileSync(path.join(i18nDir, file), "utf8"), ctx);
    }
  }
  return ctx.window;
}

/**
 * Balanced-tag innerHTML replacer for elements matching a specific attribute value
 * (e.g. data-i18n="key" or id="ui-..."). Handles nested same-name tags safely.
 */
function replaceElementInnerByAttr(html, attrName, valueMap, isRawHtmlFn) {
  const openTagRe = new RegExp(`<([a-z][a-z0-9]*)\\b([^>]*\\b${attrName}="([^"]+)"[^>]*)>`, "gi");
  let out = "";
  let pos = 0;

  while (true) {
    openTagRe.lastIndex = pos;
    const match = openTagRe.exec(html);
    if (!match) {
      out += html.slice(pos);
      break;
    }

    const tagName = match[1].toLowerCase();
    const key = match[3];
    const openStart = match.index;
    const openEnd = openTagRe.lastIndex;

    if (!(key in valueMap) || valueMap[key] == null) {
      out += html.slice(pos, openEnd);
      pos = openEnd;
      continue;
    }

    // Find matching closing tag with balanced depth for same tagName
    const tokenRe = new RegExp(`<(/?)(${tagName})\\b[^>]*>`, "gi");
    tokenRe.lastIndex = openEnd;
    let depth = 1;
    let closeStart = -1;
    let closeEnd = -1;

    while (depth > 0) {
      const tok = tokenRe.exec(html);
      if (!tok) break;
      const isClose = tok[1] === "/";
      const isSelfClosing = !isClose && /\/\s*>$/.test(tok[0]);
      if (isClose) {
        depth--;
        if (depth === 0) {
          closeStart = tok.index;
          closeEnd = tokenRe.lastIndex;
        }
      } else if (!isSelfClosing) {
        depth++;
      }
    }

    if (closeStart < 0) {
      out += html.slice(pos, openEnd);
      pos = openEnd;
      continue;
    }

    const replacement = isRawHtmlFn(key) ? String(valueMap[key]) : escapeText(valueMap[key]);
    out += html.slice(pos, openEnd) + replacement + html.slice(closeStart, closeEnd);
    pos = closeEnd;
  }

  return out;
}

function buildHreflangTags(langs, pageType) {
  const lines = [];
  const urlFor = (lang) => {
    if (pageType === "index") {
      return lang === "en" ? `${SITE_ORIGIN}/` : `${SITE_ORIGIN}/${lang}/`;
    }
    return lang === "en"
      ? `${SITE_ORIGIN}/configurator.html`
      : `${SITE_ORIGIN}/${lang}/configurator.html`;
  };
  lines.push(`  <link rel="alternate" hreflang="x-default" href="${urlFor("en")}" />`);
  for (const lang of langs) {
    lines.push(`  <link rel="alternate" hreflang="${lang}" href="${urlFor(lang)}" />`);
  }
  return lines.join("\n");
}

function buildFooterLangNav(languages, currentLang, basePrefix) {
  const links = languages.map((l) => {
    const href = basePrefix + (l.code === "en" ? "" : `${l.code}/`);
    const activeAttrs = l.code === currentLang ? ' class="active" aria-current="page"' : "";
    return `<a href="${href}" hreflang="${l.code}" lang="${l.code}"${activeAttrs}>${escapeText(l.name)}</a>`;
  });
  return `<nav class="footer-langs" aria-label="Languages">\n      ${links.join("\n      ")}\n    </nav>`;
}

function buildIndexHtml(template, lang, languages, indexDict, hasLocalizedReadme) {
  const langs = languages.map((l) => l.code);
  const isEn = lang === "en";
  const basePrefix = isEn ? "./" : "../";
  const canonicalUrl = isEn ? `${SITE_ORIGIN}/` : `${SITE_ORIGIN}/${lang}/`;

  let html = template;

  // Set <html lang="..." data-static-lang="..." data-base-prefix="...">
  html = html.replace(
    /<html\s+lang="[^"]*"\s*>/i,
    `<html lang="${lang}" data-static-lang="${lang}" data-base-prefix="${basePrefix}">`
  );

  // Pre-render all data-i18n elements for non-English languages
  if (!isEn && indexDict) {
    html = replaceElementInnerByAttr(html, "data-i18n", indexDict, () => true);

    const locTitle = stripHtml(indexDict.hero_title || "");
    const locDesc = stripHtml(indexDict.hero_lead || "");
    if (locTitle) {
      html = html.replace(/<title>[\s\S]*?<\/title>/i, `<title>${escapeText(locTitle)}</title>`);
      html = html.replace(
        /(<meta\s+property="og:title"\s+content=")[^"]*("\s*\/>)/i,
        `$1${escapeAttr(locTitle)}$2`
      );
      html = html.replace(
        /(<meta\s+name="twitter:title"\s+content=")[^"]*("\s*\/>)/i,
        `$1${escapeAttr(locTitle)}$2`
      );
    }
    if (locDesc) {
      html = html.replace(
        /(<meta\s+name="description"\s+content=")[^"]*("\s*\/>)/i,
        `$1${escapeAttr(locDesc)}$2`
      );
      html = html.replace(
        /(<meta\s+property="og:description"\s+content=")[^"]*("\s*\/>)/i,
        `$1${escapeAttr(locDesc)}$2`
      );
      html = html.replace(
        /(<meta\s+name="twitter:description"\s+content=")[^"]*("\s*\/>)/i,
        `$1${escapeAttr(locDesc)}$2`
      );
    }
  }

  // Canonical, og:url & hreflang alternates
  const hreflangBlock = buildHreflangTags(langs, "index");
  html = html.replace(
    /<link\s+rel="canonical"\s+href="[^"]*"\s*\/>/i,
    `<link rel="canonical" href="${canonicalUrl}" />\n${hreflangBlock}`
  );
  html = html.replace(
    /(<meta\s+property="og:url"\s+content=")[^"]*("\s*\/>)/i,
    `$1${canonicalUrl}$2`
  );
  html = html.replace(
    /"url":\s*"https:\/\/d-lebed\.github\.io\/esphome-bdr-ble\/"/g,
    `"url": "${canonicalUrl}"`
  );

  // Point GitHub repository links to the localized README.<lang>.md when available
  if (!isEn && hasLocalizedReadme) {
    html = html.replace(
      /href="https:\/\/github\.com\/d-lebed\/esphome-bdr-ble"/g,
      `href="https://github.com/d-lebed/esphome-bdr-ble/blob/main/README.${lang}.md"`
    );
  }

  // Inject crawlable static HTML links to all 28 language versions in footer
  html = html.replace(
    "<!-- STATIC_LANG_LINKS -->",
    buildFooterLangNav(languages, lang, basePrefix)
  );

  // Static pre-rendered pages do not need client-side index_i18n.js
  html = html.replace(/\s*<script src="\.\/i18n\/index_i18n\.js"><\/script>/g, "");

  // Rewrite shared asset script paths for subdirectory pages
  if (!isEn) {
    html = html.replace(/src="\.\/i18n\//g, 'src="../i18n/');
  }

  return html;
}

function buildConfiguratorHtml(template, lang, langs, uiDict, indexDict, hasLocalizedReadme) {
  const isEn = lang === "en";
  const basePrefix = isEn ? "./" : "../";
  const canonicalUrl = isEn
    ? `${SITE_ORIGIN}/configurator.html`
    : `${SITE_ORIGIN}/${lang}/configurator.html`;

  let html = template;

  html = html.replace(
    /<html\s+lang="[^"]*"\s*>/i,
    `<html lang="${lang}" data-static-lang="${lang}" data-base-prefix="${basePrefix}">`
  );

  if (!isEn && uiDict) {
    const locTitle = uiDict.headerTitle || "";
    const locDesc = stripHtml((indexDict && indexDict.cta_desc) || "");
    if (locTitle) {
      html = html.replace(/<title>[\s\S]*?<\/title>/i, `<title>${escapeText(locTitle)}</title>`);
    }
    if (locDesc) {
      html = html.replace(
        /(<meta\s+name="description"\s+content=")[^"]*("\s*\/>)/i,
        `$1${escapeAttr(locDesc)}$2`
      );
    }

    // Pre-render static UI chrome text so crawlers & first paint already see localized text
    const textIdMap = {
      "ui-header-title": uiDict.headerTitle,
      "save-status": uiDict.saveStatus,
      "ui-btn-docs": uiDict.btnDocs,
      "ui-btn-sel-vis": uiDict.btnSelVis,
      "ui-btn-clear": uiDict.btnClear,
      "ui-btn-reset": uiDict.btnReset,
      "ui-lbl-model": uiDict.lblModel,
      "ui-opt-all-models": uiDict.optAllModels,
      "ui-lbl-level": uiDict.lblLevel,
      "ui-tip-level-title": uiDict.tipLevelTitle,
      "ui-tip-level-desc": uiDict.tipLevelDesc,
      "ui-lbl-fg": uiDict.lblFg,
      "ui-tip-fg-title": uiDict.tipFgTitle,
      "ui-tip-fg-desc": uiDict.tipFgDesc,
      "ui-snap-open-btn": uiDict.snapOpenBtn,
      "ui-snap-open-hint": uiDict.snapOpenHint,
      "snapshot-edit-btn": uiDict.snapEdit,
      "snapshot-clear-btn": uiDict.snapClear,
      "ui-tab-all": uiDict.tabAll,
      "ui-tab-sel": uiDict.tabSel,
      "ui-tab-rw": uiDict.tabRw,
      "ui-tab-ro": uiDict.tabRo,
      "ui-only-coded": uiDict.onlyCoded,
      "ui-stats-hint": uiDict.statsHint,
      "ui-th-use": uiDict.thUse,
      "ui-th-code": uiDict.thCode,
      "ui-th-name": uiDict.thName,
      "ui-th-class": uiDict.thClass,
      "ui-th-poll": uiDict.thPoll,
      "ui-yaml-title": uiDict.yamlTitle,
      "copy-btn": uiDict.btnCopy,
      "ui-btn-download": uiDict.btnDownload,
      "ui-opt-full": uiDict.optFull,
      "ui-opt-comments": uiDict.optComments,
    };
    const htmlIdMap = {
      "ui-opt-names": uiDict.optNames,
      "ui-opt-english-names": uiDict.optEnglishNames,
      "ui-opt-prefix": uiDict.optPrefix,
    };
    html = replaceElementInnerByAttr(html, "id", textIdMap, () => false);
    html = replaceElementInnerByAttr(html, "id", htmlIdMap, () => true);
  }

  // Canonical & hreflang alternates
  const hreflangBlock = buildHreflangTags(langs, "configurator");
  html = html.replace(
    /<link\s+rel="canonical"\s+href="[^"]*"\s*\/>/i,
    `<link rel="canonical" href="${canonicalUrl}" />\n${hreflangBlock}`
  );

  // Point GitHub link to the localized README.<lang>.md when available
  if (!isEn && hasLocalizedReadme) {
    html = html.replace(
      /href="https:\/\/github\.com\/d-lebed\/esphome-bdr-ble"/g,
      `href="https://github.com/d-lebed/esphome-bdr-ble/blob/main/README.${lang}.md"`
    );
  }

  // Rewrite shared script paths and preload the language's catalog dictionary
  if (!isEn) {
    html = html.replace(/src="\.\/obd_catalog\.js"/g, 'src="../obd_catalog.js"');
    html = html.replace(/src="\.\/i18n\//g, 'src="../i18n/');
    html = html.replace(
      /(<script src="\.\.\/i18n\/lang_picker\.js"><\/script>)/,
      `$1\n  <script src="../i18n/${lang}.js"></script>`
    );
  }

  return html;
}

function buildSitemapXml(langs) {
  const today = new Date().toISOString().slice(0, 10);
  const lines = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9"',
    '        xmlns:xhtml="http://www.w3.org/1999/xhtml">',
  ];

  const emitGroup = (pageType, priority) => {
    const urlFor = (lang) => {
      if (pageType === "index") {
        return lang === "en" ? `${SITE_ORIGIN}/` : `${SITE_ORIGIN}/${lang}/`;
      }
      return lang === "en"
        ? `${SITE_ORIGIN}/configurator.html`
        : `${SITE_ORIGIN}/${lang}/configurator.html`;
    };

    for (const lang of langs) {
      lines.push("  <url>");
      lines.push(`    <loc>${urlFor(lang)}</loc>`);
      lines.push(`    <lastmod>${today}</lastmod>`);
      lines.push("    <changefreq>weekly</changefreq>");
      lines.push(`    <priority>${priority}</priority>`);
      lines.push(`    <xhtml:link rel="alternate" hreflang="x-default" href="${urlFor("en")}" />`);
      for (const alt of langs) {
        lines.push(`    <xhtml:link rel="alternate" hreflang="${alt}" href="${urlFor(alt)}" />`);
      }
      lines.push("  </url>");
    }
  };

  emitGroup("index", "1.0");
  emitGroup("configurator", "0.9");
  lines.push("</urlset>");
  return lines.join("\n") + "\n";
}

function buildSitemapTxt(langs) {
  const urls = [];
  for (const lang of langs) {
    urls.push(lang === "en" ? `${SITE_ORIGIN}/` : `${SITE_ORIGIN}/${lang}/`);
  }
  for (const lang of langs) {
    urls.push(
      lang === "en"
        ? `${SITE_ORIGIN}/configurator.html`
        : `${SITE_ORIGIN}/${lang}/configurator.html`
    );
  }
  return urls.join("\n") + "\n";
}

function copyDirRecursive(src, dst) {
  fs.mkdirSync(dst, { recursive: true });
  for (const entry of fs.readdirSync(src, { withFileTypes: true })) {
    const s = path.join(src, entry.name);
    const d = path.join(dst, entry.name);
    if (entry.isDirectory()) {
      copyDirRecursive(s, d);
    } else {
      fs.copyFileSync(s, d);
    }
  }
}

function main() {
  const win = loadI18nContext();
  const languages = win.BDR_LANGUAGES;
  const langs = languages.map((l) => l.code);
  const indexI18n = win.BDR_INDEX_I18N || {};
  const uiI18n = (win.BDR_CONFIGURATOR_I18N && win.BDR_CONFIGURATOR_I18N.ui) || {};

  const indexTemplate = fs.readFileSync(path.join(DOCS_DIR, "index.html"), "utf8");
  const configTemplate = fs.readFileSync(path.join(DOCS_DIR, "configurator.html"), "utf8");

  // Clean output directory and copy static assets
  fs.rmSync(OUT_DIR, { recursive: true, force: true });
  fs.mkdirSync(OUT_DIR, { recursive: true });

  for (const file of [".nojekyll", "robots.txt", "PROTOCOL_SPECIFICATION.md", "obd_catalog.js"]) {
    const src = path.join(DOCS_DIR, file);
    if (fs.existsSync(src)) fs.copyFileSync(src, path.join(OUT_DIR, file));
  }
  copyDirRecursive(path.join(DOCS_DIR, "i18n"), path.join(OUT_DIR, "i18n"));

  // Generate all 28 static index.html and configurator.html pages
  for (const lang of langs) {
    const dir = lang === "en" ? OUT_DIR : path.join(OUT_DIR, lang);
    fs.mkdirSync(dir, { recursive: true });
    const hasLocalizedReadme = lang !== "en" && fs.existsSync(path.join(ROOT_DIR, `README.${lang}.md`));

    const builtIndex = buildIndexHtml(indexTemplate, lang, languages, indexI18n[lang], hasLocalizedReadme);
    fs.writeFileSync(path.join(dir, "index.html"), builtIndex, "utf8");

    const builtConfig = buildConfiguratorHtml(configTemplate, lang, langs, uiI18n[lang], indexI18n[lang], hasLocalizedReadme);
    fs.writeFileSync(path.join(dir, "configurator.html"), builtConfig, "utf8");
  }

  // Generate multilingual sitemap.xml and plain-text sitemap.txt
  fs.writeFileSync(path.join(OUT_DIR, "sitemap.xml"), buildSitemapXml(langs), "utf8");
  fs.writeFileSync(path.join(OUT_DIR, "sitemap.txt"), buildSitemapTxt(langs), "utf8");

  console.log(`Built ${langs.length} languages (${langs.length * 2} HTML pages + sitemap.xml + sitemap.txt) into ${OUT_DIR}`);
}

main();
