/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

(() => {
  'use strict';

  const $ = selector => document.querySelector(selector);
  const MAX_QUERY_LENGTH = 256;
  const SEARCH_DELAY = 300;

  const svg = (path, size = 18) =>
    `<svg viewBox="0 0 24 24" width="${size}" height="${size}" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${path}</svg>`;

  const dialog = document.createElement('dialog');
  dialog.className = 'ls-dialog';
  dialog.setAttribute('aria-label', '搜索文档');
  dialog.innerHTML = `
    <div class="ls-header">
      <button class="ls-icon-btn ls-back" type="button" aria-label="关闭搜索" title="关闭搜索">
        ${svg('<path d="M19 12H5m6-6-6 6 6 6"/>', 19)}
      </button>
      <input class="ls-input" type="search" autocomplete="off" spellcheck="false" maxlength="${MAX_QUERY_LENGTH}"
        placeholder="简易搜索，暂不支持多语言和特殊符号" aria-label="搜索文档">
      <div class="ls-actions">
        <button class="ls-icon-btn ls-layout" type="button" aria-label="切换详细列表" title="切换详细列表" aria-pressed="false">
          ${svg('<path d="M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01"/>', 18)}
        </button>
        <button class="ls-icon-btn ls-clear" type="button" aria-label="清空搜索" title="清空搜索" disabled>
          ${svg('<circle cx="12" cy="12" r="9"/><path d="m9 9 6 6m0-6-6 6"/>', 18)}
        </button>
      </div>
    </div>
    <div class="ls-body">
      <div class="ls-list" role="listbox" aria-label="搜索结果"></div>
    </div>
    <div class="ls-footer">
      <a class="ls-brand" href="https://github.com/cloudcannon/pagefind" target="_blank" rel="noopener noreferrer">搜索由 Pagefind 提供</a>
      <ul class="ls-keys">
        <li><kbd>↑</kbd><kbd>↓</kbd>选择</li>
        <li><kbd>↵</kbd>打开</li>
        <li><kbd>Esc</kbd>关闭</li>
      </ul>
    </div>
  `;
  document.body.append(dialog);

  const input = dialog.querySelector('.ls-input');
  const list = dialog.querySelector('.ls-list');
  const back = dialog.querySelector('.ls-back');
  const clear = dialog.querySelector('.ls-clear');
  const layout = dialog.querySelector('.ls-layout');

  let activeIndex = -1;
  let currentResults = [];
  let currentQuery = '';
  let activeRequest = 0;
  let searchTimer = null;
  let searchLoader = null;

  function stripExt(url) {
    return url.replace(/\.html?$/, '');
  }

  function breadcrumb(url) {
    const pathPart = url.split('#')[0];
    const segments = stripExt(pathPart).replace(/\/$/, '').split('/').filter(Boolean).map(decodeURIComponent);
    if (segments.length <= 1) return [];
    const topLevels = ['api', 'guide', 'zh', 'en'];
    const start = topLevels.includes(segments[0]) ? 1 : 0;
    return segments.slice(start);
  }

  function dirLabel(url) {
    return breadcrumb(url).join(' > ');
  }

  async function loadSearchModules() {
    if (!searchLoader) {
      searchLoader = Promise.all([
        import(new URL('pagefind/pagefind.js', document.baseURI).href),
        import(new URL('assets/search/pagefind-search.js', document.baseURI).href),
      ]).then(async ([pagefind, tools]) => {
        await tools.initializePagefindSearch(pagefind);
        return { pagefind, tools };
      }).catch(error => {
        searchLoader = null;
        throw error;
      });
    }
    return searchLoader;
  }

  function selectIndex(index) {
    if (!currentResults.length) {
      activeIndex = -1;
      return;
    }
    activeIndex = Math.max(0, Math.min(index, currentResults.length - 1));
    list.querySelectorAll('.ls-item').forEach((item, i) => {
      const selected = i === activeIndex;
      item.setAttribute('aria-selected', String(selected));
      if (selected) item.scrollIntoView({ block: 'nearest' });
    });
  }

  function navigate(route) {
    closeDialog();
    window.location.assign(route);
  }

  function renderResults(results, query, tools) {
    currentResults = results;
    currentQuery = query;
    activeIndex = -1;
    list.innerHTML = '';
    if (!results.length) {
      const empty = document.createElement('div');
      empty.className = 'ls-empty';
      empty.textContent = '未找到结果';
      list.append(empty);
      return;
    }
    const heading = document.createElement('div');
    heading.className = 'ls-heading';
    heading.textContent = `共: ${results.length} 条结果`;
    list.append(heading);

    results.forEach((item, index) => {
      const title = item.meta?.title || item.title || item.route;
      const description = item.meta?.description || item.description || '';
      const sectionTitle = item.meta?.sectionTitle || '';
      const row = document.createElement('button');
      row.type = 'button';
      row.className = 'ls-item';
      row.setAttribute('role', 'option');
      row.setAttribute('aria-selected', 'false');
      row.dataset.route = item.route;
      const dir = dirLabel(item.route);
      const link = document.createElement('span');
      link.className = 'ls-link';
      if (dir) {
        const breadcrumb = document.createElement('span');
        breadcrumb.className = 'ls-breadcrumb';
        breadcrumb.textContent = dir;
        link.append(breadcrumb);
      }
      const titleWrap = document.createElement('span');
      titleWrap.className = 'ls-title';
      const headings = document.createElement('span');
      headings.className = 'ls-headings';
      headings.innerHTML = tools.highlightSearchText(title, query);
      titleWrap.append(headings);
      if (sectionTitle) {
        const section = document.createElement('span');
        section.className = 'ls-section-title';
        section.innerHTML = tools.highlightSearchText(sectionTitle, query);
        titleWrap.append(section);
      }
      link.append(titleWrap);
      const desc = document.createElement('span');
      desc.className = 'ls-des';
      if (item.description) {
        desc.innerHTML = item.description;
      } else if (description) {
        desc.innerHTML = tools.highlightSearchText(description, query);
      }
      link.append(desc);
      row.append(link);
      row.addEventListener('click', () => navigate(item.route));
      row.addEventListener('mousemove', () => {
        if (activeIndex !== index) selectIndex(index);
      });
      list.append(row);
    });
  }

  function setLoading() {
    currentResults = [];
    activeIndex = -1;
    list.innerHTML = '<div class="ls-loading"><span class="ls-spinner"></span>搜索中...</div>';
  }

  function setMessage(message) {
    currentResults = [];
    activeIndex = -1;
    list.innerHTML = '';
    const box = document.createElement('div');
    box.className = 'ls-empty';
    box.textContent = message;
    list.append(box);
  }

  function clearResults() {
    currentResults = [];
    currentQuery = '';
    activeIndex = -1;
    searchTimer && clearTimeout(searchTimer);
    activeRequest++;
    setMessage('输入关键词搜索文档');
  }

  async function performSearch(query) {
    const request = ++activeRequest;
    if (!query) {
      setMessage('输入关键词搜索文档');
      return;
    }
    setLoading();
    clearTimeout(searchTimer);
    searchTimer = setTimeout(async () => {
      try {
        const { pagefind, tools } = await loadSearchModules();
        if (request !== activeRequest || input.value.trim() !== query) return;
        const results = await tools.searchPagefind(pagefind, query.slice(0, tools.MAX_QUERY_LENGTH || MAX_QUERY_LENGTH));
        if (request !== activeRequest || input.value.trim() !== query) return;
        renderResults(results, query, tools);
      } catch {
        if (request !== activeRequest) return;
        setMessage('仅构建后的站点可使用搜索');
      }
    }, SEARCH_DELAY);
  }

  function syncControls() {
    clear.disabled = !input.value;
  }

  function openDialog() {
    if ($('#detail')?.open) return;
    const nav = $('#nav');
    if (nav?.classList.contains('open')) $('#menu')?.click();
    const toast = $('#toast');
    if (toast) toast.hidden = true;
    if (!dialog.open) dialog.showModal();
    input.focus();
    input.select();
    if (!input.value) clearResults();
  }

  function closeDialog() {
    if (dialog.open) dialog.close();
  }

  input.addEventListener('input', () => {
    syncControls();
    const query = input.value.trim();
    if (!query) {
      clearResults();
      return;
    }
    performSearch(query);
  });

  input.addEventListener('keydown', event => {
    if (event.isComposing) return;
    if (event.key === 'ArrowDown') {
      event.preventDefault();
      selectIndex(activeIndex + 1);
    } else if (event.key === 'ArrowUp') {
      event.preventDefault();
      selectIndex(activeIndex - 1);
    } else if (event.key === 'Enter') {
      if (activeIndex < 0 && currentResults.length) selectIndex(0);
      if (activeIndex >= 0 && currentResults[activeIndex]) {
        event.preventDefault();
        navigate(currentResults[activeIndex].route);
      }
    }
  });

  clear.addEventListener('click', () => {
    input.value = '';
    syncControls();
    clearResults();
    input.focus();
  });

  layout.addEventListener('click', () => {
    const detailed = dialog.classList.toggle('ls-detail');
    layout.setAttribute('aria-pressed', String(detailed));
  });

  back.addEventListener('click', closeDialog);
  dialog.addEventListener('cancel', event => {
    event.preventDefault();
    closeDialog();
  });
  dialog.addEventListener('click', event => {
    if (event.target !== dialog) return;
    const box = dialog.getBoundingClientRect();
    if (event.clientX < box.left || event.clientX > box.right ||
        event.clientY < box.top || event.clientY > box.bottom) closeDialog();
  });

  const trigger = $('#open-search');
  if (trigger) trigger.addEventListener('click', openDialog);

  window.addEventListener('keydown', event => {
    const combo = (event.metaKey || event.ctrlKey) && event.key?.toLowerCase() === 'k';
    if (!combo) return;
    event.preventDefault();
    event.stopImmediatePropagation();
    if (dialog.open) {
      input.focus();
      input.select();
    } else {
      openDialog();
    }
  }, true);

  clearResults();
})();
