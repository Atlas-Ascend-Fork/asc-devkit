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
  const $$ = selector => document.querySelectorAll(selector);
  const icons = {
    search: '<circle cx="10.5" cy="10.5" r="7.5"/><path d="m16 16 5 5"/>',
    moon: '<path d="M20.8 14a9 9 0 0 1-10.9-11A9.1 9.1 0 1 0 20.8 14Z"/>',
    sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5"/>',
    menu: '<path d="M3 6h18M3 12h18M3 18h18"/>',
    copy: '<rect x="8" y="8" width="13" height="13" rx="2.5"/><path d="M15 5a2 2 0 0 0-2-2H5a2 2 0 0 0-2 2v8a2 2 0 0 0 2 2"/>',
    book: '<path d="M12 6c-3-2-6-2-10-1v14c4-1 7-1 10 1 3-2 6-2 10-1V5c-4-1-7-1-10 1zm0 0v14"/>',
    up: '<path d="M12 20V4m-7 7 7-7 7 7"/>',
    close: '<path d="M5.5 5.5 18.5 18.5M18.5 5.5l-13 13"/>',
    clear: '<circle cx="12" cy="12" r="9"/><path d="m9 9 6 6m0-6-6 6"/>',
    diagonal: '<path d="M5.5 18.5 18 6M7.5 6H18v10.5"/>',
    right: '<path d="M4 12h16m-6-6 6 6-6 6"/>',
    simd: '<path d="M3 5h18M7 9v10m5-10v10m5-10v10M5 17l2 2 2-2m1 0 2 2 2-2m1 0 2 2 2-2"/>',
    simt: '<rect x="9.5" y="2" width="5" height="5" rx="1.2"/><path d="M12 7v9m-9 0v-4a1 1 0 0 1 1-1h16a1 1 0 0 1 1 1v4"/><circle cx="3" cy="18.5" r="2"/><circle cx="12" cy="18.5" r="2"/><circle cx="21" cy="18.5" r="2"/>',
    chat: '<path d="M8 19H6a3 3 0 0 1-3-3V7a3 3 0 0 1 3-3h12a3 3 0 0 1 3 3v9a3 3 0 0 1-3 3h-5l-5 3zM9.5 9a2.5 2.5 0 1 1 3.4 2.3c-.6.2-.9.6-.9 1.3M12 15.6h.01"/>',
    skills: '<path d="M10 3c.9 6.5 2 7.3 8 8-6 1-7.1 2-8 9-.9-7-2-8-8-9 6-.7 7.1-1.5 8-8zm9 0v5m-2.5-2.5h5M19 16v5m-2.5-2.5h5"/>',
    check: '<rect x="3" y="5.5" width="18" height="15" rx="2.5"/><path d="M6 2.5h12m-10 11 2.8 2.8L16 11"/>',
    library: '<path d="M3 4h4v16H3zm4 0h4v16H7zm6.5 1L17 4l4 15-3.5 1zM3 15h8M3 8h4"/>',
    code: '<rect x="2" y="4" width="20" height="16" rx="2.5"/><path d="m9 9-3 3 3 3m6-6 3 3-3 3"/>',
    tools: '<path d="m11 14-6.3 6.3a1.9 1.9 0 1 1-2.7-2.7l6.3-6.3A6.5 6.5 0 0 1 16 3l-4 4 1 3 3 1 4-4a6.5 6.5 0 0 1-9 7Z"/>',
    file: '<path d="M5 5a2 2 0 0 1 2-2h7l5 5v11a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2zM14 3v6h5M9 13h6m-6 4h4"/>'
  };
  const icon = name => `<svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${icons[name]}</svg>`;
  $$('i[data-icon]').forEach(el => el.innerHTML = icon(el.dataset.icon));
  const legacyKey = document.querySelector('.legacy-search kbd');
  if (legacyKey && /(Mac|iPhone|iPod|iPad)/i.test(navigator.platform)) legacyKey.textContent = '⌘ K';
  const sectionLink = `<span class="arrow">${icon('diagonal')}</span>`;
  const site = 'https://asc.gitcode.com';
  const readme = `${site}/README.md`;
  const command = `阅读 ${readme}，接入 Ascend C 能力，帮我开发验证算子。`;
  const capabilities = [
    {
      title:'知识问答', icon:'chat', color:'#3679ee',
      desc:'查询 Ascend C API 规格、硬件限制与报错排查信息。',
      prompt:`阅读 ${readme}，仅接入 Ascend C 知识问答能力，帮我查询接口规格与参数约束。`
    },
    {
      title:'原子 Skills', icon:'skills', color:'#8155df',
      desc:'按算子设计、编码、精度比对和调优场景调用技能包。',
      prompt:'请选用合适的 Ascend C Skills，为 Add 算子规划实现步骤，并说明精度比对需要哪些输入和预期结果。'
    },
    {
      title:'事实卡', icon:'check', color:'#139886',
      desc:'核对架构、数据类型和 API 约束，减少实现偏差。',
      prompt:'请根据事实卡核对 DataCopy 的数据类型和对齐约束，列出适用架构和对应的文档依据。'
    },
    {
      title:'知识库', icon:'library', color:'#ce791f',
      desc:'检索 CANNBot 中按领域整理的 Ascend C 知识。',
      prompt:'请在 Ascend C 知识库中查找 TPipe 和 TQue 的用法，说明它们怎样配合完成流水同步，并附上参考资料。'
    },
    {
      title:'算子样例', icon:'code', color:'#5064db',
      desc:'参考 Vector、Cube 算子工程结构、Tiling 和验证脚本。',
      prompt:'请找一个 Vector Add 算子样例，逐项说明工程目录、Tiling 计算、核函数和验证脚本的作用。'
    },
    {
      title:'审计与工具', icon:'tools', color:'#b35691',
      desc:'检查编译结果、比对精度、采集性能数据并审计静态规则。',
      prompt:'请列出当前算子的编译、精度、性能和静态规则检查项，逐项说明所需的环境、命令和通过条件。'
    }
  ];
  const groups = [
    ['Basic API', 'C++', 'Tensor 无需指定 Layout，由 TPipe 和 TQue 统一管理内存调度与执行同步。', ['通用算子开发','内存与同步托管'], '/api/SIMD-API/basic_api/basic_api.html', '/api/SIMD-API/basic_api/basic_api_list.html'],
    ['Tensor API', 'C++', '用 Layout 描述 Tensor 布局，将 arch、atom 和 algorithm 三层解耦。', ['精细调优','布局表达'], '/api/SIMD-API/tensor_api/tensor_api.html', '/api/SIMD-API/tensor_api/tensor_api_list.html'],
    ['C API', 'C', '通过原生指针编程，自主管控内存排布与执行同步，直接控制底层指令。', ['性能调优','原生 C 编程'], '/api/SIMD-API/c_api/README.html', '/api/SIMD-API/c_api/c_api.html'],
    ['SIMT API', 'C', '以单线程为基本编程单元，原生支持离散、不规则的并行计算。', ['离散计算','SIMT / SIMD 混合编程'], '/api/SIMT-API/overview.html', '/api/SIMT-API/SIMT_programming_intro/api_list.html']
  ];
  const guides = [
    ['入门教程','从环境准备到运行 HelloWorld，完成第一个 Ascend C 算子。','/guide/getting_started/ascend_c_overview_and_learning_path.html'],
    ['编程指南','学习 SIMD 和 SIMT 编程模型、编译运行、语言扩展与调试调优。','/guide/programming_guide/document_structure.html'],
    ['算子实践参考','结合 SIMD 和 SIMT 算子案例，学习功能调试与性能分析。','/guide/operator_practice/document_structure.html'],
    ['跨代迁移兼容性指南','了解 Ascend C API 兼容策略与 2201 到 3510 的架构迁移方法。','/guide/cross_gen_migration_guide/overview.html'],
    ['技术附录','查阅 C++ 标准支持情况、基本原理与术语表。','/guide/technical_appendix/concepts_and_terms/glossary.html'],
    ['Ascend C API','查阅 SIMD、SIMT、AI CPU、Utils 等完整接口参考。','/api/README.html']
  ];

  // Both layouts use the same content, links and artwork.
  if (root.dataset.layout === 'b') $('.module-lead').append($('.diagram'));
  $$('[data-layout-link]').forEach(link => {
    const url = new URL(location.href);
    const which = link.dataset.layoutLink;
    url.searchParams.set('layout', which);
    url.hash = '';
    link.href = url.href;
    if (which === root.dataset.layout) link.setAttribute('aria-current', 'true');
  });
  $('#capabilities').innerHTML = capabilities.map((item, index) =>
    `<button class="cap" data-module="${index}" aria-haspopup="dialog"${index === 0 ? '' : ' disabled aria-disabled="true"'}>
      <span class="cap-icon" style="--tint:${item.color}">${icon(item.icon)}</span>
      <b>${item.title}</b><span class="desc">${item.desc}</span>${sectionLink}
    </button>`).join('');
  const documents = [];
  groups.forEach(([title, lang, desc, tags, doc, list], index) => {
    const links = [doc, list].map((path, i) => {
      const action = i ? 'API 列表' : '接口文档';
      documents.push({title:`${title} · ${action}`,desc,path,icon:'code'});
      return `<a class="link" href="${site + path}" aria-label="${title} ${action}">${action}${icon('right')}</a>`;
    });
    $(index === 3 ? '#simt' : '#simd').insertAdjacentHTML('beforeend',
      `<article class="api-card"><div class="api-heading"><h4>${title}</h4><span>${lang}</span></div>
        <p>${desc}</p><div class="tags">${tags.map(tag => `<span>${tag}</span>`).join('')}</div>
        <div class="api-foot">${links.join('')}</div></article>`);
  });
  $('#guide-links').innerHTML = guides.map(([title,desc,path]) => {
    documents.push({title,desc,path,icon:'book'});
    return `<a class="resource" href="${site + path}"><h3>${title}</h3><p>${desc}</p>${sectionLink}</a>`;
  }).join('');

  const theme = $('#theme');
  function syncTheme() {
    const dark = root.dataset.theme === 'dark';
    $$('img[data-dark-src]').forEach(image => {
      const src = dark ? image.dataset.darkSrc : image.dataset.lightSrc;
      if (image.getAttribute('src') !== src) image.src = src;
    });
    theme.innerHTML = icon(dark ? 'sun' : 'moon');
    theme.setAttribute('aria-label', dark ? '切换浅色模式' : '切换深色模式');
    theme.title = theme.getAttribute('aria-label');
  }
  syncTheme();
  theme.onclick = () => {
    root.dataset.theme = root.dataset.theme === 'dark' ? 'light' : 'dark';
    try { localStorage.setItem('asc-color', root.dataset.theme); } catch {}
    const url = new URL(location.href);
    if (url.searchParams.has('theme')) {
      url.searchParams.delete('theme');
      try { history.replaceState(history.state, '', url); } catch {}
    }
    syncTheme();
  };
  const menu = $('#menu');
  const nav = $('#nav');
  function toggleNav(open) {
    nav.classList.toggle('open', open);
    menu.setAttribute('aria-expanded', String(open));
    menu.setAttribute('aria-label', open ? '收起导航' : '展开导航');
    menu.innerHTML = icon(open ? 'close' : 'menu');
  }
  menu.onclick = () => toggleNav(!nav.classList.contains('open'));
  document.addEventListener('click', event => {
    if (nav.classList.contains('open') && !event.composedPath().includes(menu)) toggleNav(false);
  });
  matchMedia('(max-width:900px)').addEventListener('change', () => toggleNav(false));
  const topButton = $('#to-top');
  const header = $('.cann-nav');
  const updateTop = () => {
    topButton.hidden = scrollY < 360;
    header?.classList.toggle('is-scrolled', scrollY > 0);
  };
  window.addEventListener('scroll', updateTop, { passive:true });
  updateTop();
  topButton.onclick = () => {
    window.scrollTo(0, 0);
    $('.brand').focus({preventScroll:true});
  };

  // Only the overall connection and Q&A have standalone commands on the source site.
  const detail = $('#detail');
  const promptField = $('#prompt');
  const toast = $('#toast');
  const status = $('#copy-status');
  let timer;
  function openDetail(index = -1) {
    toast.hidden = true;
    const item = capabilities[index];
    const example = index > 0;
    $('#detail-title').textContent = item?.title ?? '一键接入 AI';
    $('#detail-desc').textContent = item?.desc ?? '将下方指令粘贴给 AI Agent，按提示接入 Ascend C 能力。';
    $('#prompt-label').textContent = example ? '使用首页指令接入后，可这样提问' : '复制给 AI Agent 的接入指令';
    promptField.value = item?.prompt ?? command;
    $('#copy-prompt').innerHTML = icon('copy') + (example ? '复制示例' : '复制指令');
    $('#reference').href = readme;
    $('#reference').innerHTML = '查看接入说明' + icon('diagonal');
    status.textContent = '';
    detail.showModal();
  }
  $('#capabilities').addEventListener('click', event => {
    const trigger = event.target.closest('[data-module]');
    if (trigger && !trigger.disabled) openDetail(Number(trigger.dataset.module));
  });
  $('#inspect').onclick = () => openDetail();
  async function copyText(text, fromHero) {
    try {
      await navigator.clipboard.writeText(text);
      if (fromHero) {
        $('#message').textContent = '接入指令已复制，粘贴给 AI Agent 即可使用';
        toast.hidden = false;
        clearTimeout(timer);
        timer = setTimeout(() => { toast.hidden = true; }, 5000);
      } else {
        status.textContent = '已复制，可粘贴给 AI Agent。';
      }
    } catch {
      if (fromHero) openDetail();
      promptField.focus();
      promptField.select();
      status.textContent = '浏览器未允许自动复制，请手动复制选中的文字。';
    }
  }
  $('#connect').onclick = () => {
    if (!$('#connect').disabled) copyText(command, true);
  };
  $('#copy-prompt').onclick = () => copyText(promptField.value, false);
  $$('dialog').forEach(dialog => {
    dialog.querySelector('[data-close]').onclick = () => dialog.close();
    dialog.addEventListener('click', event => {
      if (event.target !== dialog) return;
      const box = dialog.getBoundingClientRect();
      if (event.clientX < box.left || event.clientX > box.right ||
          event.clientY < box.top || event.clientY > box.bottom) dialog.close();
    });
  });

  document.addEventListener('keydown', event => {
    if (!event.isComposing && event.key === 'Escape' && nav.classList.contains('open')) {
      toggleNav(false);
      menu.focus();
    }
  });
})();
