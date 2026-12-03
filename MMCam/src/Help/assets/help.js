/*
  MMCam help: one HTML file with one <section class="page"> per topic.
  This script turns it into a small offline documentation site:
  sidebar navigation, hash routing (#topic or #heading-id), full-text search,
  "On this page" list, previous / next links, theme switch and image zoom.
  Without JavaScript every topic is simply shown one after another.
*/
(function () {
  "use strict";
  var doc = document.documentElement;
  doc.classList.add("js");

  // ---------------------------------------------------------------- theme
  var THEME_KEY = "mmcam-help-theme";
  function storedTheme() { try { return localStorage.getItem(THEME_KEY); } catch (e) { return null; } }
  function applyTheme(t) { if (t) doc.setAttribute("data-theme", t); else doc.removeAttribute("data-theme"); }
  applyTheme(storedTheme());

  document.addEventListener("DOMContentLoaded", function () {
    var pages = Array.prototype.slice.call(document.querySelectorAll("section.page"));
    var nav = document.getElementById("nav");
    var toc = document.getElementById("toc");
    var content = document.getElementById("content");

    // Release builds replace the {#...} tokens; show a neutral text in a development copy
    Array.prototype.forEach.call(document.querySelectorAll("[data-version]"), function (el) {
      if (/\{#/.test(el.textContent)) el.textContent = "development build";
    });
    Array.prototype.forEach.call(document.querySelectorAll("[data-year]"), function (el) {
      if (/\{#/.test(el.textContent)) el.textContent = String(new Date().getFullYear());
    });

    // ---------------------------------------------------------------- sidebar
    var groups = {};
    var order = [];
    pages.forEach(function (p) {
      var g = p.getAttribute("data-group") || "";
      if (!groups[g]) { groups[g] = []; order.push(g); }
      groups[g].push(p);
    });
    order.forEach(function (g) {
      var box = document.createElement("div");
      box.className = "nav-group";
      if (g) { var h = document.createElement("h4"); h.textContent = g; box.appendChild(h); }
      groups[g].forEach(function (p) {
        var a = document.createElement("a");
        a.href = "#" + p.id;
        a.setAttribute("data-page", p.id);
        a.innerHTML = '<span class="dot"></span><span></span>';
        a.lastChild.textContent = p.getAttribute("data-title");
        if (p.hasAttribute("data-badge")) {
          var b = document.createElement("span"); b.className = "badge"; b.textContent = p.getAttribute("data-badge"); a.appendChild(b);
        }
        box.appendChild(a);
      });
      nav.appendChild(box);
    });

    // ---------------------------------------------------------------- pager (previous / next)
    pages.forEach(function (p, i) {
      var pager = document.createElement("div");
      pager.className = "pager";
      if (i > 0) pager.appendChild(pagerLink(pages[i - 1], "Previous", "prev"));
      else pager.appendChild(document.createElement("span"));
      if (i < pages.length - 1) pager.appendChild(pagerLink(pages[i + 1], "Next", "next"));
      p.appendChild(pager);
    });
    function pagerLink(p, label, cls) {
      var a = document.createElement("a");
      a.href = "#" + p.id; a.className = cls;
      a.innerHTML = "<small></small><b></b>";
      a.firstChild.textContent = label;
      a.lastChild.textContent = p.getAttribute("data-title");
      return a;
    }

    // ---------------------------------------------------------------- routing
    var current = null;
    function show(hash, keepScroll) {
      var id = decodeURIComponent((hash || "").replace(/^#/, ""));
      var target = id ? document.getElementById(id) : null;
      var page = target ? (target.classList.contains("page") ? target : closestPage(target)) : null;
      if (!page) page = pages[0];

      if (page !== current) {
        pages.forEach(function (p) { p.classList.toggle("active", p === page); });
        current = page;
        Array.prototype.forEach.call(nav.querySelectorAll("a"), function (a) {
          a.classList.toggle("active", a.getAttribute("data-page") === page.id);
        });
        buildToc(page);
        document.title = page.getAttribute("data-title") + " — MMCam Help";
      }
      if (target && target !== page) target.scrollIntoView({ block: "start" });
      else if (!keepScroll) window.scrollTo(0, 0);
      document.body.classList.remove("nav-open");
    }
    function closestPage(el) {
      while (el && !(el.classList && el.classList.contains("page"))) el = el.parentNode;
      return el;
    }
    window.addEventListener("hashchange", function () { show(location.hash); });

    // ---------------------------------------------------------------- "On this page"
    function buildToc(page) {
      toc.innerHTML = "";
      var heads = page.querySelectorAll("h2[id]");
      if (!heads.length) return;
      var h = document.createElement("h5"); h.textContent = "On this page"; toc.appendChild(h);
      Array.prototype.forEach.call(heads, function (el) {
        var a = document.createElement("a");
        a.href = "#" + el.id; a.textContent = el.textContent; a.setAttribute("data-for", el.id);
        toc.appendChild(a);
      });
    }
    window.addEventListener("scroll", function () {
      if (!current) return;
      var heads = current.querySelectorAll("h2[id]"), on = null;
      Array.prototype.forEach.call(heads, function (el) { if (el.getBoundingClientRect().top < 140) on = el.id; });
      Array.prototype.forEach.call(toc.querySelectorAll("a"), function (a) { a.classList.toggle("on", a.getAttribute("data-for") === on); });
    }, { passive: true });

    // ---------------------------------------------------------------- search
    var input = document.getElementById("q");
    var results = document.getElementById("results");
    var index = [];
    pages.forEach(function (p) {
      var title = p.getAttribute("data-title");
      index.push({ id: p.id, title: title, path: p.getAttribute("data-group") || "", text: textOf(p, true), weight: 3 });
      Array.prototype.forEach.call(p.querySelectorAll("h2[id], h3[id]"), function (h) {
        var text = "", el = h.nextElementSibling;
        while (el && !/^H[23]$/.test(el.tagName)) { text += " " + textOf(el, false); el = el.nextElementSibling; }
        index.push({ id: h.id, title: h.textContent, path: title, text: text, weight: 2 });
      });
    });
    function textOf(el, skipPager) {
      var clone = el.cloneNode(true);
      if (skipPager) Array.prototype.forEach.call(clone.querySelectorAll(".pager"), function (x) { x.remove(); });
      // Join text nodes with spaces so words from neighbouring elements do not run together
      var parts = [], walker = document.createTreeWalker(clone, NodeFilter.SHOW_TEXT, null);
      while (walker.nextNode()) parts.push(walker.currentNode.nodeValue);
      return parts.join(" ").replace(/\s+/g, " ").replace(/\s([.,;:)])/g, "$1").trim();
    }
    function escapeHtml(s) { return s.replace(/[&<>"]/g, function (c) { return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]; }); }
    function highlight(s, words) {
      var out = escapeHtml(s);
      words.forEach(function (w) {
        out = out.replace(new RegExp("(" + w.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + ")", "ig"), "<mark>$1</mark>");
      });
      return out;
    }
    var selected = -1;
    function search(q) {
      var words = q.toLowerCase().split(/\s+/).filter(function (w) { return w.length > 1; });
      results.innerHTML = ""; selected = -1;
      if (!words.length) { results.classList.remove("open"); return; }
      var hits = [];
      index.forEach(function (e) {
        var t = e.title.toLowerCase(), x = e.text.toLowerCase(), score = 0;
        for (var i = 0; i < words.length; i++) {
          var w = words[i], inT = t.indexOf(w) >= 0, inX = x.indexOf(w) >= 0;
          if (!inT && !inX) { score = -1; break; }
          score += (inT ? 10 : 0) + (inX ? 1 : 0);
        }
        if (score > 0) hits.push({ e: e, score: score * e.weight });
      });
      hits.sort(function (a, b) { return b.score - a.score; });
      hits = hits.slice(0, 12);
      if (!hits.length) { results.innerHTML = '<div class="empty">No results for “' + escapeHtml(q) + '”</div>'; }
      hits.forEach(function (h) {
        var e = h.e, x = e.text, lx = x.toLowerCase(), pos = lx.indexOf(words[0]);
        var start = Math.max(0, pos - 50), snip = (start > 0 ? "…" : "") + x.substr(start, 150) + (x.length > start + 150 ? "…" : "");
        var a = document.createElement("a");
        a.href = "#" + e.id;
        a.innerHTML = '<div class="r-title">' + highlight(e.title, words) + '</div>' +
          (e.path ? '<div class="r-path">' + escapeHtml(e.path) + "</div>" : "") +
          (pos >= 0 ? '<div class="r-snip">' + highlight(snip, words) + "</div>" : "");
        a.addEventListener("click", closeSearch);
        results.appendChild(a);
      });
      results.classList.add("open");
    }
    function closeSearch() { results.classList.remove("open"); input.blur(); }
    input.addEventListener("input", function () { search(input.value.trim()); });
    input.addEventListener("keydown", function (ev) {
      var links = results.querySelectorAll("a");
      if (ev.key === "ArrowDown" || ev.key === "ArrowUp") {
        ev.preventDefault();
        if (!links.length) return;
        selected = (selected + (ev.key === "ArrowDown" ? 1 : -1) + links.length) % links.length;
        Array.prototype.forEach.call(links, function (a, i) { a.classList.toggle("sel", i === selected); });
        links[selected].scrollIntoView({ block: "nearest" });
      } else if (ev.key === "Enter") {
        var go = links[Math.max(0, selected)];
        if (go) { location.hash = go.getAttribute("href"); closeSearch(); }
      } else if (ev.key === "Escape") { input.value = ""; search(""); input.blur(); }
    });
    document.addEventListener("keydown", function (ev) {
      if (ev.key === "/" && document.activeElement !== input) { ev.preventDefault(); input.focus(); input.select(); }
      if (ev.key === "Escape") closeLightbox();
    });
    document.addEventListener("click", function (ev) {
      if (!ev.target.closest(".search")) results.classList.remove("open");
    });

    // ---------------------------------------------------------------- theme switch, mobile menu
    document.getElementById("theme").addEventListener("click", function () {
      var dark = doc.getAttribute("data-theme") === "dark" ||
        (!doc.getAttribute("data-theme") && window.matchMedia("(prefers-color-scheme: dark)").matches);
      var next = dark ? "light" : "dark";
      applyTheme(next);
      try { localStorage.setItem(THEME_KEY, next); } catch (e) { /* private mode */ }
    });
    document.getElementById("menu").addEventListener("click", function () { document.body.classList.toggle("nav-open"); });

    // ---------------------------------------------------------------- image zoom
    var box = document.getElementById("lightbox");
    content.addEventListener("click", function (ev) {
      var img = ev.target.closest("figure img");
      if (!img) return;
      box.querySelector("img").src = img.src;
      var cap = img.closest("figure").querySelector("figcaption");
      box.querySelector("p").textContent = cap ? cap.textContent : "";
      box.classList.add("open");
    });
    function closeLightbox() { box.classList.remove("open"); }
    box.addEventListener("click", closeLightbox);

    show(location.hash);
  });
})();
