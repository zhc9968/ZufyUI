
(function () {
    var root = document.documentElement;
    var body = document.body;
    var siteUi = window.ZUFYDOCS_UI || {
        layout: { sidebarWidth: 268, sidebarMinWidth: 220, sidebarMaxWidth: 360 }
    };

    // -------- 主题 --------
    var themeBtn = document.getElementById('siteThemeToggle');
    var savedTheme = null;
    try { savedTheme = localStorage.getItem('zufydocs-theme'); } catch (e) {}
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
        try { localStorage.setItem('zufydocs-theme', theme); } catch (e) {}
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
        var savedSettings = JSON.parse(localStorage.getItem('zufydocs-site-settings') || 'null');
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
        try { localStorage.setItem('zufydocs-site-settings', JSON.stringify(siteSettings)); } catch (e) {}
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
        try { localStorage.removeItem('zufydocs-site-settings'); } catch (e) {}
        applySiteSettings();
    });
    document.addEventListener('click', function (event) {
        if (settingsPanel && !settingsPanel.hidden && !settingsPanel.contains(event.target) &&
            (!settingsToggle || !settingsToggle.contains(event.target))) {
            setSettingsPanel(false);
        }
    });
    applySiteSettings();

    // -------- 语言选择：国旗菜单与本地偏好 --------
    var localePicker = document.getElementById('siteLocalePicker');
    var localeButton = document.getElementById('siteLocaleButton');
    var localeMenu = document.getElementById('siteLocaleMenu');
    var localeCloseTimer = null;
    function setLocaleMenu(open) {
        if (!localeButton || !localeMenu) return;
        localeButton.setAttribute('aria-expanded', open ? 'true' : 'false');
        if (open) {
            clearTimeout(localeCloseTimer);
            localeMenu.hidden = false;
            localeMenu.classList.remove('closing');
            var option = localeMenu.querySelector('.site-locale-option');
            if (option) option.focus();
        } else if (!localeMenu.hidden) {
            localeMenu.classList.add('closing');
            localeCloseTimer = setTimeout(function () {
                localeMenu.hidden = true;
                localeMenu.classList.remove('closing');
            }, 110);
        }
    }
    if (localeButton && localeMenu) {
        localeButton.addEventListener('click', function (event) {
            event.stopPropagation();
            setLocaleMenu(localeMenu.hidden || localeMenu.classList.contains('closing'));
        });
        localeMenu.querySelectorAll('.site-locale-option').forEach(function (option) {
            option.addEventListener('click', function () {
                try { localStorage.setItem('zufydocs-site-locale', option.getAttribute('data-locale')); } catch (e) {}
                window.location.href = option.getAttribute('data-href');
            });
        });
        document.addEventListener('click', function (event) {
            if (!localePicker.contains(event.target)) setLocaleMenu(false);
        });
    }

    // -------- 侧栏：桌面折叠、移动抽屉、拖拽调宽 --------
    var desktopQuery = window.matchMedia('(min-width: 1001px)');
    var navToggle = document.getElementById('siteNavToggle');
    var navOverlay = document.getElementById('siteMobileOverlay');
    var resizeHandle = document.getElementById('siteResizeHandle');
    var sidebarState = { collapsed: root.getAttribute('data-site-sidebar') === 'collapsed', width: siteUi.layout.sidebarWidth };
    try {
        var storedSidebar = JSON.parse(localStorage.getItem('zufydocs-site-sidebar') || 'null');
        if (storedSidebar) {
            sidebarState.collapsed = storedSidebar.collapsed === true;
            if (Number.isFinite(storedSidebar.width)) sidebarState.width = Math.min(siteUi.layout.sidebarMaxWidth, Math.max(siteUi.layout.sidebarMinWidth, storedSidebar.width));
        }
    } catch (e) {}
    function saveSidebar() {
        try { localStorage.setItem('zufydocs-site-sidebar', JSON.stringify(sidebarState)); } catch (e) {}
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
                sidebarState.width = Math.min(siteUi.layout.sidebarMaxWidth, Math.max(siteUi.layout.sidebarMinWidth, startWidth + moveEvent.clientX - startX));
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
            sidebarState.width = Math.min(siteUi.layout.sidebarMaxWidth, Math.max(siteUi.layout.sidebarMinWidth, sidebarState.width + (event.key === 'ArrowRight' ? 12 : -12)));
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

    // -------- 列表指示器：按 ListView 的指示器位置切换逻辑移动 --------
    var navIndicator = document.getElementById('siteNavIndicator');
    var navScroller = document.querySelector('.site-sidebar-scroll');
    var navLinks = Array.prototype.slice.call(document.querySelectorAll('.site-sidebar .site-nav-home, .site-sidebar .site-nav-link'));
    function saveNavScroll() {
        if (!navScroller) return;
        try { sessionStorage.setItem('zufydocs-nav-scroll', String(navScroller.scrollTop)); } catch (e) {}
    }
    if (navScroller) {
        var savedNavScroll = NaN;
        try { savedNavScroll = Number(sessionStorage.getItem('zufydocs-nav-scroll')); } catch (e) {}
        if (Number.isFinite(savedNavScroll) && savedNavScroll >= 0) {
            navScroller.scrollTop = savedNavScroll;
            requestAnimationFrame(function () { navScroller.scrollTop = savedNavScroll; });
        }
        navScroller.addEventListener('scroll', saveNavScroll, { passive: true });
    }
    function navIndicatorGeometry(link) {
        if (!link) return null;
        return {
            top: link.offsetTop + link.offsetHeight * 0.2,
            left: link.offsetLeft,
            height: link.offsetHeight * 0.6
        };
    }
    function animateListIndicator(element, targetTop, animate) {
        if (!element) return;
        if (element._indicatorFrame) cancelAnimationFrame(element._indicatorFrame);
        var motion = element._indicatorMotion || { top: targetTop, last: 0 };
        if (!animate) {
            motion.top = targetTop;
            element.style.top = targetTop + 'px';
            element._indicatorMotion = motion;
            return;
        }
        motion.last = performance.now();
        function step(now) {
            var dt = Math.min(0.1, Math.max(0, (now - motion.last) / 1000));
            motion.last = now;
            var factor = 1 - Math.exp(-dt * 18);
            motion.top += (targetTop - motion.top) * factor;
            if (Math.abs(targetTop - motion.top) < 0.01) motion.top = targetTop;
            element.style.top = motion.top + 'px';
            if (Math.abs(targetTop - motion.top) >= 0.01) {
                element._indicatorFrame = requestAnimationFrame(step);
            }
        }
        element._indicatorMotion = motion;
        element._indicatorFrame = requestAnimationFrame(step);
    }
    function placeNavIndicator(geometry, animate) {
        if (!navIndicator || !geometry) return;
        navIndicator.style.left = geometry.left + 'px';
        navIndicator.style.height = geometry.height + 'px';
        navIndicator.style.opacity = '1';
        animateListIndicator(navIndicator, geometry.top, animate === true);
    }
    var activeNavLink = document.querySelector('.site-sidebar .site-nav-home[aria-current="page"], .site-sidebar .site-nav-link[aria-current="page"]');
    var currentNavGeometry = navIndicatorGeometry(activeNavLink);
    if (navIndicator && currentNavGeometry) {
        var previousNavGeometry = null;
        try { previousNavGeometry = JSON.parse(sessionStorage.getItem('zufydocs-nav-indicator') || 'null'); } catch (e) {}
        if (previousNavGeometry && Number.isFinite(previousNavGeometry.top)) {
            navIndicator.style.left = previousNavGeometry.left + 'px';
            navIndicator.style.height = previousNavGeometry.height + 'px';
            navIndicator.style.opacity = '1';
            animateListIndicator(navIndicator, previousNavGeometry.top, false);
            requestAnimationFrame(function () { placeNavIndicator(currentNavGeometry, true); });
        } else {
            placeNavIndicator(currentNavGeometry, false);
        }
        navLinks.forEach(function (link) {
            link.addEventListener('click', function () {
                var next = navIndicatorGeometry(link);
                if (next && link.hasAttribute('href')) {
                    try {
                        sessionStorage.setItem('zufydocs-nav-indicator', JSON.stringify(currentNavGeometry || next));
                        saveNavScroll();
                    } catch (e) {}
                }
            });
        });
    }

    // -------- 页内目录：折叠、滚动高亮与平滑跳转 --------
    var tocCollapse = document.getElementById('siteTocCollapse');
    var tocCollapsed = false;
    try { tocCollapsed = localStorage.getItem('zufydocs-site-toc-collapsed') === '1'; } catch (e) {}
    function applyTocCollapsed(value) {
        tocCollapsed = value === true;
        body.classList.toggle('site-toc-collapsed', tocCollapsed);
        if (tocCollapse) tocCollapse.setAttribute('aria-expanded', tocCollapsed ? 'false' : 'true');
        try { localStorage.setItem('zufydocs-site-toc-collapsed', tocCollapsed ? '1' : '0'); } catch (e) {}
    }
    applyTocCollapsed(tocCollapsed);
    if (tocCollapse) tocCollapse.addEventListener('click', function () {
        applyTocCollapsed(!tocCollapsed);
        requestAnimationFrame(refreshTocLayout);
    });
    var tocState = {};
    try { tocState = JSON.parse(localStorage.getItem('zufydocs-site-toc-state') || '{}'); } catch (e) { tocState = {}; }
    document.querySelectorAll('.site-toc .toc-caret[data-toc]').forEach(function (button) {
        var slug = button.getAttribute('data-toc');
        var item = button.closest('li');
        if (tocState[slug]) item.classList.add('collapsed');
        button.addEventListener('click', function (event) {
            event.preventDefault();
            event.stopPropagation();
            item.classList.toggle('collapsed');
            tocState[slug] = item.classList.contains('collapsed');
            try { localStorage.setItem('zufydocs-site-toc-state', JSON.stringify(tocState)); } catch (e) {}
            requestAnimationFrame(refreshTocLayout);
        });
    });
    var tocLinks = Array.prototype.slice.call(document.querySelectorAll('.site-toc .toc-list a[data-target]'));
    var tocTargets = tocLinks.map(function (link) { return document.getElementById(link.getAttribute('data-target')); });
    var tocScroller = document.getElementById('siteToc');
    var tocIndicator = document.getElementById('siteTocIndicator');
    var lastTocIndex = -2;
    function placeTocIndicator(link, animate) {
        if (!tocIndicator) return;
        if (!link) {
            tocIndicator.style.opacity = '0';
            return;
        }
        tocIndicator.style.left = link.offsetLeft + 'px';
        tocIndicator.style.height = (link.offsetHeight * 0.6) + 'px';
        tocIndicator.style.opacity = '1';
        animateListIndicator(tocIndicator, link.offsetTop + link.offsetHeight * 0.2, animate === true);
    }
    function refreshTocLayout() {
        spyToc();
        if (tocLinks[lastTocIndex]) placeTocIndicator(tocLinks[lastTocIndex], false);
    }
    function spyToc() {
        if (!tocLinks.length) return;
        var position = window.scrollY + 145;
        var current = -1;
        for (var i = 0; i < tocTargets.length; i++) {
            var target = tocTargets[i];
            if (target && target.offsetTop <= position) current = i;
        }
        if (current < 0) current = 0;
        tocLinks.forEach(function (link, index) { link.classList.toggle('active', index === current); });
        if (current !== lastTocIndex) {
            placeTocIndicator(tocLinks[current], lastTocIndex >= 0);
            lastTocIndex = current;
        }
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
    var searchMetaUrl = window.ZUFYDOCS_SEARCH_META_URL || '';
    var searchItems = [];
    var searchIndexPromise = null;
    var searchIndexReady = false;
    var searchCachePrefix = 'zufydocs-search-v1:';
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
            var meta = window.ZUFYDOCS_SEARCH_META || { shards: [] };
            var rootPrefix = body.getAttribute('data-root') || '';
            var shardPaths = meta.shards || [];
            var version = meta.version || shardPaths.join('|');
            var cacheBase = searchCachePrefix + version + ':';
            var cached = {};
            var missing = [];
            shardPaths.forEach(function (path) {
                try {
                    var raw = localStorage.getItem(cacheBase + path);
                    var parsed = raw ? JSON.parse(raw) : null;
                    if (Array.isArray(parsed)) cached[path] = parsed;
                    else missing.push(path);
                } catch (e) {
                    missing.push(path);
                }
            });
            window.ZUFYDOCS_SEARCH_SHARDS = [];
            return Promise.all(missing.map(function (path) {
                return loadScript(rootPrefix + path);
            })).then(function () {
                window.ZUFYDOCS_SEARCH_SHARDS = window.ZUFYDOCS_SEARCH_SHARDS || [];
                var loaded = {};
                window.ZUFYDOCS_SEARCH_SHARDS.forEach(function (entry) {
                    if (entry && entry.path && Array.isArray(entry.items)) {
                        loaded[entry.path] = entry.items;
                        try {
                            localStorage.setItem(cacheBase + entry.path, JSON.stringify(entry.items));
                        } catch (e) {}
                    }
                });
                searchItems = [];
                shardPaths.forEach(function (path) {
                    var items = loaded[path] || cached[path] || [];
                    searchItems = searchItems.concat(items);
                });
                try {
                    var stale = [];
                    for (var i = 0; i < localStorage.length; i++) {
                        var key = localStorage.key(i);
                        if (key && key.indexOf(searchCachePrefix) === 0 && key.indexOf(cacheBase) !== 0) stale.push(key);
                    }
                    stale.forEach(function (key) { localStorage.removeItem(key); });
                } catch (e) {}
                searchIndexReady = true;
            });
        }).catch(function (error) {
            searchIndexPromise = null;
            searchIndexReady = false;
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
    function moveSearchListIndicator(row) {
        if (!searchResults) return;
        var indicator = searchResults.querySelector('.site-search-list-indicator');
        if (!indicator) {
            indicator = document.createElement('div');
            indicator.className = 'site-search-list-indicator';
            indicator.setAttribute('aria-hidden', 'true');
            searchResults.appendChild(indicator);
        }
        if (!row) {
            indicator.style.opacity = '0';
            return;
        }
        var targetTop = row.offsetTop + row.offsetHeight * 0.2;
        var shouldAnimate = indicator.style.opacity === '1' && !!indicator._indicatorMotion;
        indicator.style.height = (row.offsetHeight * 0.6) + 'px';
        indicator.style.left = '0px';
        indicator.style.opacity = '1';
        animateListIndicator(indicator, targetTop, shouldAnimate);
    }
    function setActiveResult(index) {
        var rows = searchResults.querySelectorAll('.site-search-result');
        if (!rows.length) return;
        activeResult = (index + rows.length) % rows.length;
        rows.forEach(function (row, i) { row.classList.toggle('active', i === activeResult); });
        moveSearchListIndicator(rows[activeResult]);
        rows[activeResult].scrollIntoView({ block: 'nearest' });
    }
    function renderSearch() {
        if (!searchInput || !searchResults) return;
        var rawQuery = searchInput.value.trim();
        var query = rawQuery.toLowerCase();
        searchResults.innerHTML = '';
        activeResult = -1;
        if (!searchIndexReady) {
            searchResults.innerHTML = '<div class="site-search-empty">Updating search index…</div>';
            searchResults.classList.add('open');
            loadSearchIndex().then(function () {
                renderSearch();
            }).catch(function () {
                searchResults.innerHTML = '<div class="site-search-empty">Failed to load the search index</div>';
                searchResults.classList.add('open');
            });
            return;
        }
        if (!query) {
            searchResults.innerHTML = '<div class="site-search-summary">Type to search every page</div>';
            searchResults.classList.add('open');
            return;
        }
        var meta = window.ZUFYDOCS_SEARCH_META || {};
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
        searchInput.addEventListener('focus', renderSearch);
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
        if (event.key === 'Escape' && localeMenu && !localeMenu.hidden) {
            setLocaleMenu(false);
            if (localeButton) localeButton.focus();
        }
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

    // -------- 正文图片预览：灯箱、缩放、拖拽与画廊切换 --------
    var imageGallery = Array.prototype.slice.call(document.querySelectorAll('.site-prose img')).filter(function (image) {
        return !image.hasAttribute('data-no-preview');
    });
    var imageLightbox = null;
    var lightboxStage, lightboxImage, lightboxCaption, lightboxCounter;
    var lightboxPrev, lightboxNext, lightboxClose, lightboxScale;
    var lightboxIndex = 0, lightboxZoom = 1, lightboxX = 0, lightboxY = 0;
    var lightboxTrigger = null, lightboxDrag = null, lightboxMoved = false, lightboxSuppressClick = false;
    function makeLightboxButton(label, className, text) {
        var button = document.createElement('button');
        button.type = 'button';
        button.className = 'site-image-lightbox-button ' + className;
        button.setAttribute('aria-label', label);
        button.title = label;
        button.textContent = text;
        return button;
    }
    function ensureImageLightbox() {
        if (imageLightbox) return;
        imageLightbox = document.createElement('dialog');
        imageLightbox.className = 'site-image-lightbox';
        imageLightbox.setAttribute('aria-label', 'Image preview');
        var surface = document.createElement('div');
        surface.className = 'site-image-lightbox-surface';
        lightboxStage = document.createElement('div');
        lightboxStage.className = 'site-image-lightbox-stage';
        lightboxImage = document.createElement('img');
        lightboxImage.className = 'site-image-lightbox-image';
        lightboxImage.alt = '';
        lightboxImage.draggable = false;
        lightboxStage.appendChild(lightboxImage);
        lightboxClose = makeLightboxButton('Close image preview', 'site-image-lightbox-close', '\u2715');
        lightboxPrev = makeLightboxButton('Previous image', 'site-image-lightbox-prev', '\u2039');
        lightboxNext = makeLightboxButton('Next image', 'site-image-lightbox-next', '\u203a');
        var bar = document.createElement('div');
        bar.className = 'site-image-lightbox-bar';
        lightboxCounter = document.createElement('span');
        lightboxCounter.className = 'site-image-lightbox-counter';
        lightboxCaption = document.createElement('span');
        lightboxCaption.className = 'site-image-lightbox-caption';
        var zoom = document.createElement('span');
        zoom.className = 'site-image-lightbox-zoom';
        var zoomOut = makeLightboxButton('Zoom out', 'site-image-zoom-out', '\u2212');
        var scale = makeLightboxButton('Reset zoom', 'site-image-zoom-reset', '1:1');
        lightboxScale = document.createElement('span');
        lightboxScale.className = 'site-image-lightbox-scale';
        var zoomIn = makeLightboxButton('Zoom in', 'site-image-zoom-in', '+');
        zoom.appendChild(zoomOut); zoom.appendChild(scale); zoom.appendChild(lightboxScale); zoom.appendChild(zoomIn);
        bar.appendChild(lightboxCounter); bar.appendChild(lightboxCaption); bar.appendChild(zoom);
        surface.appendChild(lightboxStage); surface.appendChild(lightboxClose);
        surface.appendChild(lightboxPrev); surface.appendChild(lightboxNext); surface.appendChild(bar);
        imageLightbox.appendChild(surface);
        document.body.appendChild(imageLightbox);
        function setLightboxZoom(value) {
            lightboxZoom = Math.min(8, Math.max(0.25, value));
            if (lightboxZoom <= 1.001) { lightboxZoom = 1; lightboxX = 0; lightboxY = 0; }
            else {
                var maxX = lightboxImage.clientWidth * (lightboxZoom - 1) * 0.5;
                var maxY = lightboxImage.clientHeight * (lightboxZoom - 1) * 0.5;
                lightboxX = Math.min(maxX, Math.max(-maxX, lightboxX));
                lightboxY = Math.min(maxY, Math.max(-maxY, lightboxY));
            }
            lightboxImage.style.transform = 'translate3d(' + lightboxX + 'px,' + lightboxY + 'px,0) scale(' + lightboxZoom + ')';
            lightboxStage.classList.toggle('zoomed', lightboxZoom > 1.001);
            lightboxScale.textContent = Math.round(lightboxZoom * 100) + '%';
        }
        function showLightboxImage(index) {
            lightboxIndex = (index + imageGallery.length) % imageGallery.length;
            var source = imageGallery[lightboxIndex];
            lightboxImage.src = source.currentSrc || source.src;
            lightboxImage.alt = source.alt || '';
            lightboxCaption.textContent = source.alt || '';
            lightboxCaption.hidden = !source.alt;
            lightboxCounter.textContent = (lightboxIndex + 1) + ' / ' + imageGallery.length;
            lightboxPrev.disabled = lightboxNext.disabled = imageGallery.length < 2;
            lightboxZoom = 1; lightboxX = 0; lightboxY = 0; lightboxMoved = false;
            setLightboxZoom(1);
        }
        function closeLightbox() {
            if (!imageLightbox || !imageLightbox.open) return;
            if (imageLightbox.close) imageLightbox.close();
            else imageLightbox.removeAttribute('open');
        }
        lightboxClose.addEventListener('click', closeLightbox);
        lightboxPrev.addEventListener('click', function () { showLightboxImage(lightboxIndex - 1); });
        lightboxNext.addEventListener('click', function () { showLightboxImage(lightboxIndex + 1); });
        zoomOut.addEventListener('click', function () { setLightboxZoom(lightboxZoom / 1.25); });
        zoomIn.addEventListener('click', function () { setLightboxZoom(lightboxZoom * 1.25); });
        scale.addEventListener('click', function () { setLightboxZoom(1); });
        lightboxStage.addEventListener('click', function (event) {
            if (event.target === lightboxStage) closeLightbox();
        });
        lightboxImage.addEventListener('click', function () {
            if (lightboxMoved || lightboxSuppressClick) { lightboxMoved = false; lightboxSuppressClick = false; return; }
            setLightboxZoom(lightboxZoom > 1.001 ? 1 : 2);
        });
        lightboxStage.addEventListener('wheel', function (event) {
            event.preventDefault();
            setLightboxZoom(lightboxZoom * (event.deltaY < 0 ? 1.12 : 1 / 1.12));
        }, { passive: false });
        lightboxStage.addEventListener('pointerdown', function (event) {
            if (event.button !== 0) return;
            lightboxDrag = { id: event.pointerId, startX: event.clientX, startY: event.clientY, x: lightboxX, y: lightboxY };
            lightboxStage.setPointerCapture(event.pointerId);
            if (lightboxZoom > 1.001) lightboxStage.classList.add('dragging');
        });
        lightboxStage.addEventListener('pointermove', function (event) {
            if (!lightboxDrag || lightboxDrag.id !== event.pointerId) return;
            var dx = event.clientX - lightboxDrag.startX;
            var dy = event.clientY - lightboxDrag.startY;
            if (Math.abs(dx) + Math.abs(dy) > 4) lightboxMoved = true;
            if (lightboxZoom > 1.001) {
                lightboxX = lightboxDrag.x + dx;
                lightboxY = lightboxDrag.y + dy;
                setLightboxZoom(lightboxZoom);
            }
        });
        lightboxStage.addEventListener('pointerup', function (event) {
            if (!lightboxDrag || lightboxDrag.id !== event.pointerId) return;
            var dx = event.clientX - lightboxDrag.startX;
            lightboxDrag = null;
            lightboxStage.classList.remove('dragging');
            if (lightboxZoom <= 1.001 && Math.abs(dx) > 60 && imageGallery.length > 1) {
                lightboxSuppressClick = true;
                showLightboxImage(lightboxIndex + (dx < 0 ? 1 : -1));
            }
            setTimeout(function () { lightboxMoved = false; }, 0);
        });
        lightboxStage.addEventListener('pointercancel', function () {
            lightboxDrag = null;
            lightboxStage.classList.remove('dragging');
            setTimeout(function () { lightboxMoved = false; }, 0);
        });
        imageLightbox.addEventListener('close', function () {
            body.classList.remove('site-lightbox-open');
            lightboxStage.classList.remove('dragging');
            if (lightboxTrigger) lightboxTrigger.focus();
        });
        imageLightbox.addEventListener('cancel', function (event) {
            event.preventDefault();
            closeLightbox();
        });
        imageLightbox.addEventListener('keydown', function (event) {
            if (event.key === 'ArrowLeft' && imageGallery.length > 1) { event.preventDefault(); showLightboxImage(lightboxIndex - 1); }
            else if (event.key === 'ArrowRight' && imageGallery.length > 1) { event.preventDefault(); showLightboxImage(lightboxIndex + 1); }
            else if (event.key === '+' || event.key === '=') { event.preventDefault(); setLightboxZoom(lightboxZoom * 1.25); }
            else if (event.key === '-') { event.preventDefault(); setLightboxZoom(lightboxZoom / 1.25); }
            else if (event.key === '0') { event.preventDefault(); setLightboxZoom(1); }
        });
        imageLightbox._showImage = showLightboxImage;
    }
    function openImageLightbox(index, trigger) {
        ensureImageLightbox();
        lightboxTrigger = trigger;
        imageLightbox._showImage(index);
        body.classList.add('site-lightbox-open');
        if (imageLightbox.showModal) imageLightbox.showModal();
        else imageLightbox.setAttribute('open', '');
        lightboxClose.focus();
    }
    imageGallery.forEach(function (image, index) {
        image.tabIndex = 0;
        image.setAttribute('role', 'button');
        image.setAttribute('aria-label', 'Image preview');
        image.addEventListener('click', function () { openImageLightbox(index, image); });
        image.addEventListener('keydown', function (event) {
            if (event.key === 'Enter' || event.key === ' ') {
                event.preventDefault();
                openImageLightbox(index, image);
            }
        });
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
