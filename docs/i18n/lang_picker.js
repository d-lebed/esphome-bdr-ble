// Shared custom 28-language dropdown picker for docs/index.html & docs/configurator.html
// Avoids native <select> viewport overflow & Safari AppKit emoji lag.
(function () {
  const LANGUAGES = [
    { code: "en", flag: "🇬🇧", name: "English" },
    { code: "bg", flag: "🇧🇬", name: "Български" },
    { code: "cs", flag: "🇨🇿", name: "Čeština" },
    { code: "da", flag: "🇩🇰", name: "Dansk" },
    { code: "de", flag: "🇩🇪", name: "Deutsch" },
    { code: "et", flag: "🇪🇪", name: "Eesti" },
    { code: "el", flag: "🇬🇷", name: "Ελληνικά" },
    { code: "es", flag: "🇪🇸", name: "Español" },
    { code: "fr", flag: "🇫🇷", name: "Français" },
    { code: "hr", flag: "🇭🇷", name: "Hrvatski" },
    { code: "it", flag: "🇮🇹", name: "Italiano" },
    { code: "lv", flag: "🇱🇻", name: "Latviešu" },
    { code: "lt", flag: "🇱🇹", name: "Lietuvių" },
    { code: "hu", flag: "🇭🇺", name: "Magyar" },
    { code: "nl", flag: "🇳🇱", name: "Nederlands" },
    { code: "nb", flag: "🇳🇴", name: "Norsk" },
    { code: "pl", flag: "🇵🇱", name: "Polski" },
    { code: "pt", flag: "🇵🇹", name: "Português" },
    { code: "ro", flag: "🇷🇴", name: "Română" },
    { code: "ru", flag: "🇷🇺", name: "Русский" },
    { code: "sk", flag: "🇸🇰", name: "Slovenčina" },
    { code: "sl", flag: "🇸🇮", name: "Slovenščina" },
    { code: "sr", flag: "🇷🇸", name: "Srpski" },
    { code: "fi", flag: "🇫🇮", name: "Suomi" },
    { code: "sv", flag: "🇸🇪", name: "Svenska" },
    { code: "tr", flag: "🇹🇷", name: "Türkçe" },
    { code: "uk", flag: "🇺🇦", name: "Українська" },
    { code: "zh", flag: "🇨🇳", name: "中文" }
  ];

  const LANG_BY_CODE = new Map(LANGUAGES.map(l => [l.code, l]));

  function injectStyles() {
    if (document.getElementById("bdr-lang-picker-styles")) return;
    const style = document.createElement("style");
    style.id = "bdr-lang-picker-styles";
    style.textContent = `
      .bdr-lang-picker {
        position: relative;
        display: inline-flex;
      }
      .bdr-lang-trigger {
        display: inline-flex;
        align-items: center;
        gap: 7px;
        background: var(--panel-alt, #263349);
        color: var(--text, #f1f5f9);
        border: 1px solid var(--border, #334155);
        border-radius: 8px;
        padding: 8px 12px;
        font-family: inherit;
        font-size: 13.5px;
        font-weight: 600;
        line-height: 1.2;
        cursor: pointer;
        white-space: nowrap;
        transition: border-color 0.15s ease, box-shadow 0.15s ease, color 0.15s ease;
      }
      .bdr-lang-picker[data-size="sm"] .bdr-lang-trigger {
        border-radius: 6px;
        padding: 5px 10px;
        font-size: 12.5px;
      }
      @media (max-width: 640px) {
        .bdr-lang-trigger {
          padding: 6px 9px;
          font-size: 12.5px;
          gap: 5px;
          max-width: 140px;
        }
        .bdr-lang-trigger > span:nth-child(2) {
          overflow: hidden;
          text-overflow: ellipsis;
        }
      }
      .bdr-lang-trigger:hover,
      .bdr-lang-trigger:focus-visible,
      .bdr-lang-trigger[aria-expanded="true"] {
        outline: none;
        border-color: var(--accent, #38bdf8);
        color: var(--text, #f1f5f9);
        box-shadow: 0 0 0 2px rgba(56, 189, 248, 0.18);
      }
      .bdr-lang-caret {
        font-size: 10px;
        color: var(--muted, #94a3b8);
        transition: transform 0.15s ease;
        margin-left: 1px;
      }
      .bdr-lang-trigger[aria-expanded="true"] .bdr-lang-caret {
        transform: rotate(180deg);
        color: var(--accent, #38bdf8);
      }
      .bdr-lang-menu {
        position: fixed;
        top: 0;
        left: 0;
        z-index: 950;
        display: none;
        grid-template-columns: repeat(3, minmax(0, 1fr));
        gap: 3px;
        width: min(490px, calc(100vw - 24px));
        padding: 8px;
        overflow-y: auto;
        overscroll-behavior: contain;
        background: var(--panel, #1e293b);
        border: 1px solid var(--border, #334155);
        border-radius: 10px;
        box-shadow: 0 18px 44px rgba(0, 0, 0, 0.55);
      }
      .bdr-lang-menu.open {
        display: grid;
      }
      @media (max-width: 560px) {
        .bdr-lang-menu {
          grid-template-columns: repeat(2, minmax(0, 1fr));
          width: min(340px, calc(100vw - 24px));
        }
      }
      @media (max-width: 420px) {
        .bdr-lang-menu {
          grid-template-columns: 1fr;
          width: min(260px, calc(100vw - 24px));
        }
      }
      .bdr-lang-option {
        display: flex;
        align-items: center;
        gap: 7px;
        width: 100%;
        padding: 6px 9px;
        border: 1px solid transparent;
        border-radius: 6px;
        background: transparent;
        color: var(--text, #f1f5f9);
        font-family: inherit;
        font-size: 12.5px;
        font-weight: 500;
        text-align: left;
        text-decoration: none;
        cursor: pointer;
        white-space: nowrap;
        overflow: hidden;
        transition: background 0.1s ease, border-color 0.1s ease, color 0.1s ease;
      }
      .bdr-lang-option:hover,
      .bdr-lang-option:focus-visible {
        outline: none;
        background: rgba(56, 189, 248, 0.12);
        border-color: rgba(56, 189, 248, 0.35);
        color: #f8fafc;
        text-decoration: none;
      }
      .bdr-lang-option.active {
        background: rgba(56, 189, 248, 0.18);
        border-color: rgba(56, 189, 248, 0.55);
        color: var(--accent, #38bdf8);
        font-weight: 600;
      }
      .bdr-lang-flag {
        font-size: 14px;
        line-height: 1;
        flex-shrink: 0;
      }
      .bdr-lang-name {
        flex: 1;
        min-width: 0;
        overflow: hidden;
        text-overflow: ellipsis;
      }
      .bdr-lang-check {
        font-size: 11px;
        color: var(--accent, #38bdf8);
        opacity: 0;
        flex-shrink: 0;
      }
      .bdr-lang-option.active .bdr-lang-check {
        opacity: 1;
      }
    `;
    document.head.appendChild(style);
  }

  window.BDR_LANGUAGES = LANGUAGES;

  window.initBdrLangPicker = function initBdrLangPicker(containerId, onSelect, urlForLang) {
    injectStyles();
    const host = document.getElementById(containerId);
    if (!host) return null;

    host.classList.add("bdr-lang-picker");
    host.innerHTML = "";

    const trigger = document.createElement("button");
    trigger.type = "button";
    trigger.className = "bdr-lang-trigger";
    trigger.setAttribute("aria-haspopup", "listbox");
    trigger.setAttribute("aria-expanded", "false");
    trigger.setAttribute("aria-label", "Language selector");

    const trigFlag = document.createElement("span");
    trigFlag.className = "bdr-lang-flag";
    const trigName = document.createElement("span");
    const trigCaret = document.createElement("span");
    trigCaret.className = "bdr-lang-caret";
    trigCaret.textContent = "▾";

    trigger.appendChild(trigFlag);
    trigger.appendChild(trigName);
    trigger.appendChild(trigCaret);
    host.appendChild(trigger);

    const menu = document.createElement("div");
    menu.className = "bdr-lang-menu";
    menu.setAttribute("role", "listbox");
    menu.setAttribute("aria-label", "Languages");

    const optionButtons = [];
    for (const lang of LANGUAGES) {
      const href = typeof urlForLang === "function" ? urlForLang(lang.code) : "";
      const btn = document.createElement(href ? "a" : "button");
      if (href) {
        btn.href = href;
        btn.setAttribute("hreflang", lang.code);
        btn.setAttribute("lang", lang.code);
      } else {
        btn.type = "button";
      }
      btn.className = "bdr-lang-option";
      btn.setAttribute("role", "option");
      btn.setAttribute("aria-selected", "false");
      btn.dataset.lang = lang.code;

      const f = document.createElement("span");
      f.className = "bdr-lang-flag";
      f.textContent = lang.flag;
      const n = document.createElement("span");
      n.className = "bdr-lang-name";
      n.textContent = lang.name;
      const c = document.createElement("span");
      c.className = "bdr-lang-check";
      c.textContent = "✓";

      btn.appendChild(f);
      btn.appendChild(n);
      btn.appendChild(c);
      btn.addEventListener("click", (e) => {
        if (href && (e.metaKey || e.ctrlKey || e.shiftKey || e.altKey || e.button !== 0)) {
          return;
        }
        if (href) e.preventDefault();
        setValue(lang.code);
        close(true);
        if (typeof onSelect === "function") onSelect(lang.code);
      });
      menu.appendChild(btn);
      optionButtons.push(btn);
    }
    document.body.appendChild(menu);

    let currentCode = "en";
    let isOpen = false;

    function setValue(code) {
      const entry = LANG_BY_CODE.get(code) || LANG_BY_CODE.get("en");
      currentCode = entry.code;
      trigFlag.textContent = entry.flag;
      trigName.textContent = entry.name;
      for (const btn of optionButtons) {
        const isActive = btn.dataset.lang === currentCode;
        btn.classList.toggle("active", isActive);
        btn.setAttribute("aria-selected", isActive ? "true" : "false");
      }
    }

    function positionMenu() {
      if (!isOpen) return;
      const margin = 12;
      const gap = 6;
      const rect = trigger.getBoundingClientRect();
      const vw = window.innerWidth;
      const vh = window.innerHeight;

      const preferredW = vw <= 420 ? 260 : (vw <= 560 ? 340 : 490);
      const menuW = Math.min(preferredW, vw - margin * 2);
      menu.style.width = menuW + "px";

      // Prefer right-aligned with trigger so header buttons on the right stay inside viewport
      let left = rect.right - menuW;
      if (left < margin) left = rect.left;
      if (left + menuW > vw - margin) left = vw - margin - menuW;
      if (left < margin) left = margin;

      const spaceBelow = vh - rect.bottom - gap - margin;
      const spaceAbove = rect.top - gap - margin;
      const openBelow = spaceBelow >= 340 || spaceBelow >= spaceAbove;
      const maxH = Math.max(160, openBelow ? spaceBelow : spaceAbove);
      menu.style.maxHeight = Math.floor(maxH) + "px";
      menu.style.left = Math.round(left) + "px";

      if (openBelow) {
        menu.style.top = Math.round(rect.bottom + gap) + "px";
        menu.style.bottom = "auto";
      } else {
        menu.style.top = "auto";
        menu.style.bottom = Math.round(vh - rect.top + gap) + "px";
      }
    }

    function open() {
      if (isOpen) return;
      isOpen = true;
      menu.classList.add("open");
      trigger.setAttribute("aria-expanded", "true");
      positionMenu();
      const activeBtn = menu.querySelector(".bdr-lang-option.active");
      if (activeBtn) {
        activeBtn.scrollIntoView({ block: "nearest" });
      }
    }

    function close(returnFocus) {
      if (!isOpen) return;
      isOpen = false;
      menu.classList.remove("open");
      trigger.setAttribute("aria-expanded", "false");
      if (returnFocus) trigger.focus();
    }

    trigger.addEventListener("click", (e) => {
      e.stopPropagation();
      if (isOpen) close(false);
      else open();
    });

    trigger.addEventListener("keydown", (e) => {
      if (e.key === "ArrowDown" || e.key === "Enter" || e.key === " ") {
        e.preventDefault();
        open();
        const activeBtn = menu.querySelector(".bdr-lang-option.active") || optionButtons[0];
        if (activeBtn) activeBtn.focus();
      }
    });

    menu.addEventListener("keydown", (e) => {
      const idx = optionButtons.indexOf(document.activeElement);
      const cols = window.innerWidth <= 420 ? 1 : (window.innerWidth <= 560 ? 2 : 3);
      if (e.key === "Escape") {
        e.preventDefault();
        close(true);
      } else if (e.key === "ArrowDown" && idx >= 0) {
        e.preventDefault();
        optionButtons[Math.min(optionButtons.length - 1, idx + cols)].focus();
      } else if (e.key === "ArrowUp" && idx >= 0) {
        e.preventDefault();
        optionButtons[Math.max(0, idx - cols)].focus();
      } else if (e.key === "ArrowRight" && idx >= 0) {
        e.preventDefault();
        optionButtons[Math.min(optionButtons.length - 1, idx + 1)].focus();
      } else if (e.key === "ArrowLeft" && idx >= 0) {
        e.preventDefault();
        optionButtons[Math.max(0, idx - 1)].focus();
      } else if (e.key === "Home") {
        e.preventDefault();
        optionButtons[0].focus();
      } else if (e.key === "End") {
        e.preventDefault();
        optionButtons[optionButtons.length - 1].focus();
      }
    });

    document.addEventListener("click", (e) => {
      if (isOpen && !menu.contains(e.target) && !host.contains(e.target)) {
        close(false);
      }
    });

    document.addEventListener("keydown", (e) => {
      if (isOpen && e.key === "Escape") {
        close(true);
      }
    });

    window.addEventListener("resize", () => {
      if (isOpen) positionMenu();
    });

    window.addEventListener("scroll", () => {
      if (isOpen) positionMenu();
    }, { passive: true });

    setValue("en");
    return { setValue, open, close };
  };
})();
