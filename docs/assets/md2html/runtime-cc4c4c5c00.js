
(function () {
    var root = document.documentElement;
    var body = document.body;

    // -------- 主题 --------
    var themeBtn = document.getElementById('siteThemeToggle');
    var savedTheme = null;
    try { savedTheme = localStorage.getItem('md2html-theme'); } catch (e) {}
    var prefersDark = window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches;
    var initialTheme = root.getAttribute('data-theme');
    var theme = savedTheme || ((initialTheme && initialTheme !== 'auto') ? initialTheme : (prefersDark ? 'dark' : 'light'));
    function applyTheme(value) {
        root.setAttribute('data-theme', value);
        if (themeBtn) {
            themeBtn.textContent = value === 'dark' ? '\u2600' : '\u263D';
            themeBtn.setAttribute('aria-label', 'Toggle theme (light / dark)');
        }
    }
    applyTheme(theme);
    if (themeBtn) themeBtn.addEventListener('click', function () {
        theme = root.getAttribute('data-theme') === 'dark' ? 'light' : 'dark';
        try { localStorage.setItem('md2html-theme', theme); } catch (e) {}
        applyTheme(theme);
    });

    // -------- 站点设置：阅读辅助、代码换行、动效 --------
    var settingsDefaults = { readingAid: false, codeWrap: false, motion: true };
    var defaultsNode = document.getElementById('siteSettingsDefaults');
    if (defaultsNode) {
        try { settingsDefaults = JSON.parse(defaultsNode.textContent); } catch (e) {}
    }
    var siteSettings = {};
    Object.keys(settingsDefaults).forEach(function (key) { siteSettings[key] = settingsDefaults[key]; });
    try {
        var savedSettings = JSON.parse(localStorage.getItem('md2html-site-settings') || 'null');
        if (savedSettings && typeof savedSettings === 'object') {
            Object.keys(siteSettings).forEach(function (key) {
                if (typeof savedSettings[key] === 'boolean') siteSettings[key] = savedSettings[key];
            });
        }
    } catch (e) {}
    var settingsToggle = document.getElementById('siteSettingsToggle');
    var settingsPanel = document.getElementById('siteSettingsPanel');
    var settingsClose = document.getElementById('siteSettingsClose');
    var settingsReset = document.getElementById('siteSettingsReset');
    var settingInputs = Array.prototype.slice.call(document.querySelectorAll('[data-site-setting]'));
    function saveSettings() {
        try { localStorage.setItem('md2html-site-settings', JSON.stringify(siteSettings)); } catch (e) {}
    }
    function applySiteSettings() {
        body.classList.toggle('site-show-reading-aid', siteSettings.readingAid === true);
        body.classList.toggle('site-code-wrap', siteSettings.codeWrap === true);
        root.setAttribute('data-site-motion', siteSettings.motion === false ? 'off' : 'on');
        settingInputs.forEach(function (input) {
            input.checked = siteSettings[input.getAttribute('data-site-setting')] === true;
        });
    }
    function setSettingsPanel(open) {
        if (!settingsPanel || !settingsToggle) return;
        settingsPanel.hidden = !open;
        settingsToggle.setAttribute('aria-expanded', open ? 'true' : 'false');
        if (open) {
            var first = settingsPanel.querySelector('input, button');
            if (first) first.focus();
        }
    }
    settingInputs.forEach(function (input) {
        input.addEventListener('change', function () {
            siteSettings[input.getAttribute('data-site-setting')] = input.checked;
            saveSettings();
            applySiteSettings();
        });
    });
    if (settingsToggle) settingsToggle.addEventListener('click', function (event) {
        event.stopPropagation();
        setSettingsPanel(settingsPanel ? settingsPanel.hidden : false);
    });
    if (settingsClose) settingsClose.addEventListener('click', function () { setSettingsPanel(false); });
    if (settingsReset) settingsReset.addEventListener('click', function () {
        siteSettings = {};
        Object.keys(settingsDefaults).forEach(function (key) { siteSettings[key] = settingsDefaults[key]; });
        try { localStorage.removeItem('md2html-site-settings'); } catch (e) {}
        applySiteSettings();
    });
    document.addEventListener('click', function (event) {
        if (settingsPanel && !settingsPanel.hidden && !settingsPanel.contains(event.target) &&
            (!settingsToggle || !settingsToggle.contains(event.target))) {
            setSettingsPanel(false);
        }
    });
    applySiteSettings();

    // -------- 侧栏：桌面折叠、移动抽屉、拖拽调宽 --------
    var desktopQuery = window.matchMedia('(min-width: 1001px)');
    var navToggle = document.getElementById('siteNavToggle');
    var navOverlay = document.getElementById('siteMobileOverlay');
    var resizeHandle = document.getElementById('siteResizeHandle');
    var sidebarState = { collapsed: root.getAttribute('data-site-sidebar') === 'collapsed', width: 268 };
    try {
        var storedSidebar = JSON.parse(localStorage.getItem('md2html-site-sidebar') || 'null');
        if (storedSidebar) {
            sidebarState.collapsed = storedSidebar.collapsed === true;
            if (Number.isFinite(storedSidebar.width)) sidebarState.width = Math.min(360, Math.max(220, storedSidebar.width));
        }
    } catch (e) {}
    function saveSidebar() {
        try { localStorage.setItem('md2html-site-sidebar', JSON.stringify(sidebarState)); } catch (e) {}
    }
    function applySidebar() {
        var collapsed = desktopQuery.matches && sidebarState.collapsed;
        root.setAttribute('data-site-sidebar', collapsed ? 'collapsed' : 'expanded');
        root.style.setProperty('--site-sidebar-width', sidebarState.width + 'px');
        if (!desktopQuery.matches) {
            collapsed = false;
            root.setAttribute('data-site-sidebar', 'expanded');
        }
        if (navToggle) {
            var expanded = desktopQuery.matches ? !collapsed : body.classList.contains('site-mobile-nav');
            navToggle.setAttribute('aria-expanded', expanded ? 'true' : 'false');
            navToggle.setAttribute('aria-label', desktopQuery.matches
                ? (collapsed ? 'Expand sidebar' : 'Collapse sidebar')
                : (body.classList.contains('site-mobile-nav') ? 'Close navigation' : 'Open navigation'));
        }
    }
    if (navToggle) navToggle.addEventListener('click', function () {
        if (desktopQuery.matches) {
            sidebarState.collapsed = !sidebarState.collapsed;
            saveSidebar();
        } else {
            body.classList.toggle('site-mobile-nav');
        }
        applySidebar();
    });
    if (navOverlay) navOverlay.addEventListener('click', function () {
        body.classList.remove('site-mobile-nav');
        applySidebar();
    });
    if (resizeHandle) {
        resizeHandle.addEventListener('pointerdown', function (event) {
            if (!desktopQuery.matches) return;
            event.preventDefault();
            var startX = event.clientX;
            var startWidth = sidebarState.width;
            resizeHandle.setPointerCapture(event.pointerId);
            function move(moveEvent) {
                sidebarState.width = Math.min(360, Math.max(220, startWidth + moveEvent.clientX - startX));
                root.style.setProperty('--site-sidebar-width', sidebarState.width + 'px');
            }
            function finish() {
                resizeHandle.removeEventListener('pointermove', move);
                resizeHandle.removeEventListener('pointerup', finish);
                resizeHandle.removeEventListener('pointercancel', finish);
                saveSidebar();
            }
            resizeHandle.addEventListener('pointermove', move);
            resizeHandle.addEventListener('pointerup', finish);
            resizeHandle.addEventListener('pointercancel', finish);
        });
        resizeHandle.addEventListener('keydown', function (event) {
            if (event.key !== 'ArrowLeft' && event.key !== 'ArrowRight') return;
            event.preventDefault();
            sidebarState.width = Math.min(360, Math.max(220, sidebarState.width + (event.key === 'ArrowRight' ? 12 : -12)));
            root.style.setProperty('--site-sidebar-width', sidebarState.width + 'px');
            resizeHandle.setAttribute('aria-valuenow', String(sidebarState.width));
            saveSidebar();
        });
    }
    function handleViewportChange() {
        if (desktopQuery.matches) body.classList.remove('site-mobile-nav');
        applySidebar();
    }
    applySidebar();
    if (desktopQuery.addEventListener) desktopQuery.addEventListener('change', handleViewportChange);
    else if (desktopQuery.addListener) desktopQuery.addListener(handleViewportChange);

    // -------- 页内目录：折叠、滚动高亮与平滑跳转 --------
    var tocState = {};
    try { tocState = JSON.parse(localStorage.getItem('md2html-site-toc-state') || '{}'); } catch (e) { tocState = {}; }
    document.querySelectorAll('.site-toc .toc-caret[data-toc]').forEach(function (button) {
        var slug = button.getAttribute('data-toc');
        var item = button.closest('li');
        if (tocState[slug]) item.classList.add('collapsed');
        button.addEventListener('click', function (event) {
            event.preventDefault();
            event.stopPropagation();
            item.classList.toggle('collapsed');
            tocState[slug] = item.classList.contains('collapsed');
            try { localStorage.setItem('md2html-site-toc-state', JSON.stringify(tocState)); } catch (e) {}
        });
    });
    var tocLinks = Array.prototype.slice.call(document.querySelectorAll('.site-toc .toc-list a[data-target]'));
    var tocTargets = tocLinks.map(function (link) { return document.getElementById(link.getAttribute('data-target')); });
    var tocScroller = document.getElementById('siteToc');
    function spyToc() {
        if (!tocLinks.length) return;
        var position = window.scrollY + 145;
        var current = -1;
        for (var i = 0; i < tocTargets.length; i++) {
            var target = tocTargets[i];
            if (target && target.offsetTop <= position) current = i;
        }
        tocLinks.forEach(function (link, index) { link.classList.toggle('active', index === current); });
        if (current >= 0 && tocScroller) {
            var active = tocLinks[current];
            var linkRect = active.getBoundingClientRect();
            var boxRect = tocScroller.getBoundingClientRect();
            if (linkRect.top < boxRect.top + 8 || linkRect.bottom > boxRect.bottom - 8) {
                tocScroller.scrollTop += linkRect.top - boxRect.top - tocScroller.clientHeight / 2 + linkRect.height / 2;
            }
        }
    }
    window.addEventListener('scroll', spyToc, { passive: true });
    window.addEventListener('resize', spyToc);
    spyToc();
    tocLinks.forEach(function (link) {
        link.addEventListener('click', function (event) {
            var target = document.getElementById(link.getAttribute('data-target'));
            if (!target) return;
            event.preventDefault();
            var top = target.getBoundingClientRect().top + window.scrollY - 86;
            window.scrollTo({ top: top, behavior: 'smooth' });
            if (history.replaceState) history.replaceState(null, '', '#' + link.getAttribute('data-target'));
        });
    });

    // -------- 阅读辅助 --------
    var readingToggle = document.getElementById('readingAidToggle');
    if (readingToggle) readingToggle.addEventListener('click', function () {
        readingToggle.closest('.reading-aid').classList.toggle('open');
    });

    // -------- 复制与返回顶部 --------
    function writeClipboard(text) {
        if (navigator.clipboard && window.isSecureContext) return navigator.clipboard.writeText(text);
        return new Promise(function (resolve, reject) {
            var area = document.createElement('textarea');
            area.value = text;
            area.style.position = 'fixed';
            area.style.opacity = '0';
            document.body.appendChild(area);
            area.select();
            try {
                if (document.execCommand('copy')) resolve();
                else reject(new Error('copy failed'));
            } catch (error) { reject(error); }
            document.body.removeChild(area);
        });
    }
    document.querySelectorAll('[data-copy-source]').forEach(function (button) {
        button.addEventListener('click', function () {
            var source = document.querySelector(button.getAttribute('data-copy-source'));
            if (!source) return;
            var oldLabel = button.textContent;
            writeClipboard(source.textContent).then(function () {
                button.textContent = 'Copied!';
                setTimeout(function () { button.textContent = oldLabel; }, 1800);
            }).catch(function () {});
        });
    });
    var backTop = document.getElementById('siteBackTop');
    if (backTop) {
        window.addEventListener('scroll', function () { backTop.classList.toggle('show', window.scrollY > 420); }, { passive: true });
        backTop.addEventListener('click', function () { window.scrollTo({ top: 0, behavior: 'smooth' }); });
    }

    // -------- 全站搜索：按需加载分片索引、字段权重、键盘选择 --------
    var search = document.getElementById('siteSearch');
    var searchInput = document.getElementById('siteSearchInput');
    var searchResults = document.getElementById('siteSearchResults');
    var searchMetaUrl = window.MD2HTML_SEARCH_META_URL || '';
    var searchItems = [];
    var searchIndexPromise = null;
    var activeResult = -1;
    function closeSearch() {
        if (!searchResults || !search) return;
        searchResults.classList.remove('open');
        searchResults.innerHTML = '';
        activeResult = -1;
    }
    function snippet(text, query) {
        text = text || '';
        var lower = text.toLowerCase();
        var at = lower.indexOf(query);
        if (at < 0) return text.slice(0, 170) + (text.length > 170 ? '…' : '');
        var start = Math.max(0, at - 55);
        var end = Math.min(text.length, at + query.length + 120);
        return (start > 0 ? '…' : '') + text.slice(start, end) + (end < text.length ? '…' : '');
    }
    function resultHref(item) {
        var route = item.route || '';
        var anchor = item.anchor ? '#' + encodeURIComponent(item.anchor) : '';
        return (body.getAttribute('data-root') || '') + route + 'index.html' + anchor;
    }
    function loadScript(src) {
        return new Promise(function (resolve, reject) {
            var script = document.createElement('script');
            script.src = src;
            script.onload = resolve;
            script.onerror = function () { reject(new Error('search resource failed')); };
            document.head.appendChild(script);
        });
    }
    function loadSearchIndex() {
        if (searchIndexPromise) return searchIndexPromise;
        if (!searchMetaUrl) return Promise.reject(new Error('search index is not configured'));
        searchIndexPromise = loadScript(searchMetaUrl).then(function () {
            var meta = window.MD2HTML_SEARCH_META || { shards: [] };
            var rootPrefix = body.getAttribute('data-root') || '';
            return Promise.all((meta.shards || []).map(function (path) {
                return loadScript(rootPrefix + path);
            })).then(function () {
                window.MD2HTML_SEARCH_SHARDS = window.MD2HTML_SEARCH_SHARDS || [];
                searchItems = [];
                (window.MD2HTML_SEARCH_SHARDS || []).forEach(function (shard) {
                    searchItems = searchItems.concat(shard);
                });
            });
        }).catch(function (error) {
            searchIndexPromise = null;
            throw error;
        });
        return searchIndexPromise;
    }
    function fieldScore(value, query, weight, prefixWeight, prefixEnabled) {
        var text = (value || '').toLowerCase();
        if (!text || !query) return 0;
        if (text === query) return weight * 2.2;
        var at = text.indexOf(query);
        if (at < 0) return 0;
        if (at === 0 || text.indexOf(' ' + query) >= 0) return weight + (prefixEnabled ? prefixWeight : 0);
        return weight;
    }
    function setActiveResult(index) {
        var rows = searchResults.querySelectorAll('.site-search-result');
        if (!rows.length) return;
        activeResult = (index + rows.length) % rows.length;
        rows.forEach(function (row, i) { row.classList.toggle('active', i === activeResult); });
        rows[activeResult].scrollIntoView({ block: 'nearest' });
    }
    function renderSearch() {
        if (!searchInput || !searchResults) return;
        var rawQuery = searchInput.value.trim();
        var query = rawQuery.toLowerCase();
        searchResults.innerHTML = '';
        activeResult = -1;
        if (!query) {
            searchResults.innerHTML = '<div class="site-search-summary">Type to search every page</div>';
            searchResults.classList.add('open');
            return;
        }
        if (searchIndexPromise === null) {
            searchResults.innerHTML = '<div class="site-search-empty">Loading search index…</div>';
            searchResults.classList.add('open');
            loadSearchIndex().then(function () {
                if (searchInput.value.trim() === rawQuery) renderSearch();
            }).catch(function () {
                searchResults.innerHTML = '<div class="site-search-empty">Failed to load the search index</div>';
                searchResults.classList.add('open');
            });
            return;
        }
        if (!searchItems.length && window.MD2HTML_SEARCH_SHARDS === undefined) return;
        var meta = window.MD2HTML_SEARCH_META || {};
        var weights = meta.weights || {};
        var prefixEnabled = meta.prefix !== false;
        var scored = [];
        searchItems.forEach(function (item) {
            var score =
                fieldScore(item.title, query, weights.title || 8, weights.prefix || 3, prefixEnabled) +
                fieldScore(item.page, query, weights.page || 4, weights.prefix || 3, prefixEnabled) +
                fieldScore(item.group, query, weights.group || 2, weights.prefix || 3, prefixEnabled) +
                fieldScore(item.description, query, weights.description || 2, weights.prefix || 3, prefixEnabled) +
                fieldScore(item.text, query, weights.text || 1, weights.prefix || 3, prefixEnabled);
            if (score > 0) scored.push({ item: item, score: score });
        });
        scored.sort(function (a, b) { return b.score - a.score; });
        scored = scored.slice(0, 30);
        if (!scored.length) {
            searchResults.innerHTML = '<div class="site-search-empty">No matches</div>';
            searchResults.classList.add('open');
            return;
        }
        var summary = document.createElement('div');
        summary.className = 'site-search-summary';
        summary.textContent = scored.length + ' · ' + query;
        searchResults.appendChild(summary);
        scored.forEach(function (entry) {
            var item = entry.item;
            var link = document.createElement('a');
            link.className = 'site-search-result';
            link.href = resultHref(item);
            var title = document.createElement('strong');
            title.textContent = item.title || item.page || '';
            var meta = document.createElement('small');
            meta.textContent = [item.page, item.group].filter(Boolean).join(' · ');
            var copy = document.createElement('span');
            copy.textContent = snippet(item.text || item.description || '', query);
            link.appendChild(title);
            link.appendChild(meta);
            link.appendChild(copy);
            link.addEventListener('click', closeSearch);
            searchResults.appendChild(link);
        });
        searchResults.classList.add('open');
    }
    if (search && searchInput && searchResults) {
        searchInput.addEventListener('focus', function () { if (searchInput.value.trim()) renderSearch(); });
        searchInput.addEventListener('input', renderSearch);
        searchInput.addEventListener('keydown', function (event) {
            if (event.key === 'ArrowDown') { event.preventDefault(); setActiveResult(activeResult + 1); }
            else if (event.key === 'ArrowUp') { event.preventDefault(); setActiveResult(activeResult - 1); }
            else if (event.key === 'Enter' && activeResult >= 0) {
                var row = searchResults.querySelectorAll('.site-search-result')[activeResult];
                if (row) window.location.href = row.href;
            } else if (event.key === 'Escape') {
                searchInput.blur();
                closeSearch();
            }
        });
        document.addEventListener('click', function (event) {
            if (!search.contains(event.target)) closeSearch();
        });
    }
    document.addEventListener('keydown', function (event) {
        if (event.key === 'Escape' && settingsPanel && !settingsPanel.hidden) {
            setSettingsPanel(false);
            if (settingsToggle) settingsToggle.focus();
        }
        if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'k') {
            event.preventDefault();
            if (searchInput) { searchInput.focus(); searchInput.select(); }
        }
        if (event.key === 'Escape' && body.classList.contains('site-mobile-nav')) {
            body.classList.remove('site-mobile-nav');
            applySidebar();
        }
    });
})();

function copyCode(id, button) {
    var code = document.getElementById(id);
    if (!code) return;
    var oldLabel = button.textContent;
    var text = code.textContent;
    function done() {
        button.classList.add('copied');
        button.textContent = 'Copied!';
        setTimeout(function () {
            button.classList.remove('copied');
            button.textContent = oldLabel || 'Copy';
        }, 1800);
    }
    if (navigator.clipboard && window.isSecureContext) {
        navigator.clipboard.writeText(text).then(done).catch(function () {});
        return;
    }
    var area = document.createElement('textarea');
    area.value = text;
    area.style.position = 'fixed';
    area.style.opacity = '0';
    document.body.appendChild(area);
    area.select();
    try { if (document.execCommand('copy')) done(); } catch (error) {}
    document.body.removeChild(area);
}
function animateButton(button) { button.classList.add('hover'); }
function resetButton(button) { button.classList.remove('hover'); }
function animateFeature(item) { item.classList.add('hover'); }
function resetFeature(item) { item.classList.remove('hover'); }
