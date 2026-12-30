<!--
  Copyright (c) 2026 Huawei Technologies Co., Ltd.
  This program is free software, you can redistribute it and/or modify it under the terms and conditions of
  CANN Open Software License Agreement Version 2.0 (the "License").
  Please refer to the License for details. You may not use this file except in compliance with the License.
  THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
  INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
  See LICENSE in the root of the software repository for the full text of the License.
-->

<script setup>
import { computed, nextTick, onMounted, onUnmounted, ref } from 'vue'
import { useData } from 'vitepress'
import Search from './Search.vue'
import heroLight from './home-assets/asc-harness-rim.png'
import heroDark from './home-assets/asc-harness-rim-dark.png'
import cannLogo from './home-assets/nav/cann-logo.png'

const { isDark } = useData()

const AGENT_FEATURES_ENABLED = false
const KNOWLEDGE_QA_ENABLED = true
const readme = 'https://asc.gitcode.com/README.md'
const command = `阅读 ${readme}，接入 Ascend C 能力，帮我开发验证算子。`

const iconPaths = {
  copy: '<rect x="8" y="8" width="13" height="13" rx="2.5"/><path d="M15 5a2 2 0 0 0-2-2H5a2 2 0 0 0-2 2v8a2 2 0 0 0 2 2"/>',
  book: '<path d="M12 6c-3-2-6-2-10-1v14c4-1 7-1 10 1 3-2 6-2 10-1V5c-4-1-7-1-10 1zm0 0v14"/>',
  close: '<path d="M5.5 5.5 18.5 18.5M18.5 5.5l-13 13"/>',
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
  moon: '<path d="M20.8 14a9 9 0 0 1-10.9-11A9.1 9.1 0 1 0 20.8 14Z"/>',
  sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5"/>',
  menu: '<path d="M3 6h18M3 12h18M3 18h18"/>',
}

function iconSvg(name, size = 18) {
  return `<svg viewBox="0 0 24 24" width="${size}" height="${size}" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${iconPaths[name] || ''}</svg>`
}

const capabilities = [
  {
    title: '知识问答',
    icon: 'chat',
    color: '#3679ee',
    desc: '查询 Ascend C API 规格、硬件限制与报错排查信息。',
    prompt: `阅读 ${readme}，仅接入 Ascend C 知识问答能力，帮我查询接口规格与参数约束。`,
  },
  {
    title: '原子 Skills',
    icon: 'skills',
    color: '#8155df',
    desc: '按算子设计、编码、精度比对和调优场景调用技能包。',
    prompt: '请选用合适的 Ascend C Skills，为 Add 算子规划实现步骤，并说明精度比对需要哪些输入和预期结果。',
  },
  {
    title: '事实卡',
    icon: 'check',
    color: '#139886',
    desc: '核对架构、数据类型和 API 约束，减少实现偏差。',
    prompt: '请根据事实卡核对 DataCopy 的数据类型和对齐约束，列出适用架构和对应的文档依据。',
  },
  {
    title: '知识库',
    icon: 'library',
    color: '#ce791f',
    desc: '检索 CANNBot 中按领域整理的 Ascend C 知识。',
    prompt: '请在 Ascend C 知识库中查找 TPipe 和 TQue 的用法，说明它们怎样配合完成流水同步，并附上参考资料。',
  },
  {
    title: '算子样例',
    icon: 'code',
    color: '#5064db',
    desc: '参考 Vector、Cube 算子工程结构、Tiling 和验证脚本。',
    prompt: '请找一个 Vector Add 算子样例，逐项说明工程目录、Tiling 计算、核函数和验证脚本的作用。',
  },
  {
    title: '审计与工具',
    icon: 'tools',
    color: '#b35691',
    desc: '检查编译结果、比对精度、采集性能数据并审计静态规则。',
    prompt: '请列出当前算子的编译、精度、性能和静态规则检查项，逐项说明所需的环境、命令和通过条件。',
  },
]

const groups = [
  {
    title: 'C API',
    lang: 'C',
    desc: '通过原生指针编程，自主管控内存排布与执行同步，直接控制底层指令。',
    tags: ['性能调优', '原生 C 编程'],
    doc: '/api/SIMD-API/c_api/README',
    list: '/api/SIMD-API/c_api/c_api',
  },
  {
    title: 'Tensor API',
    lang: 'C++',
    desc: '用 Layout 描述 Tensor 布局，将 arch、atom 和 algorithm 三层解耦。',
    tags: ['精细调优', '布局表达'],
    doc: '/api/SIMD-API/tensor_api/tensor_api',
    list: '/api/SIMD-API/tensor_api/tensor_api_list',
  },
  {
    title: 'Basic API',
    lang: 'C++',
    desc: 'Tensor 无需指定 Layout，由 TPipe 和 TQue 统一管理内存调度与执行同步。',
    tags: ['通用算子开发', '内存与同步托管'],
    doc: '/api/SIMD-API/basic_api/basic_api',
    list: '/api/SIMD-API/basic_api/basic_api_list',
  },
  {
    title: 'SIMT API',
    lang: 'C',
    desc: '以单线程为基本编程单元，原生支持离散、不规则的并行计算。',
    tags: ['离散计算', 'SIMT / SIMD 混合编程'],
    doc: '/api/SIMT-API/overview',
    list: '/api/SIMT-API/SIMT_programming_intro/api_list',
  },
]

const simdGroups = computed(() => groups.slice(0, 3))
const simtGroups = computed(() => groups.slice(3))

const resources = [
  { title: '入门教程', desc: '从环境准备到运行 HelloWorld，完成第一个 Ascend C 算子。', path: '/guide/getting_started/ascend_c_overview_and_learning_path' },
  { title: '编程指南', desc: '学习 SIMD 和 SIMT 编程模型、编译运行、语言扩展与调试调优。', path: '/guide/programming_guide/document_structure' },
  { title: '算子实践参考', desc: '结合 SIMD 和 SIMT 算子案例，学习功能调试与性能分析。', path: '/guide/operator_practice/document_structure' },
  { title: '跨代迁移兼容性指南', desc: '了解 Ascend C API 兼容策略与 2201 到 3510 的架构迁移方法。', path: '/guide/cross_gen_migration_guide/overview' },
  { title: '技术附录', desc: '查阅 C++ 标准支持情况、基本原理与术语表。', path: '/guide/technical_appendix/concepts_and_terms/glossary' },
  { title: 'Ascend C API', desc: '查阅 SIMD、SIMT、AI CPU、Utils 等完整接口参考。', path: '/api/README' },
]

const navOpen = ref(false)
const scrolled = ref(false)

function closeNav() {
  navOpen.value = false
}

function toggleTheme() {
  isDark.value = !isDark.value
}

function handleScroll() {
  scrolled.value = window.scrollY > 0
}

function handleDocumentClick(event) {
  if (!navOpen.value) return
  if (event.target instanceof Element && event.target.closest('.cann-nav')) return
  closeNav()
}

const mobileQuery = typeof window !== 'undefined' ? window.matchMedia('(max-width: 900px)') : null

onMounted(() => {
  handleScroll()
  window.addEventListener('scroll', handleScroll, { passive: true })
  document.addEventListener('click', handleDocumentClick)
  mobileQuery?.addEventListener('change', closeNav)
})

onUnmounted(() => {
  window.removeEventListener('scroll', handleScroll)
  document.removeEventListener('click', handleDocumentClick)
  mobileQuery?.removeEventListener('change', closeNav)
})

const detailEl = ref(null)
const detailItem = ref(null)
const detailStatus = ref('')
const detailExample = ref(false)

function openDetail(index) {
  if (index !== 0 || !KNOWLEDGE_QA_ENABLED) return
  detailItem.value = capabilities[index]
  detailExample.value = index > 0
  detailStatus.value = ''
  if (typeof window === 'undefined') return
  nextTick(() => detailEl.value?.showModal())
}

function closeDetail() {
  if (detailEl.value?.open) detailEl.value.close()
  detailStatus.value = ''
}

function copyText(text) {
  if (navigator.clipboard?.writeText) {
    return navigator.clipboard.writeText(text)
  }
  const textarea = document.createElement('textarea')
  textarea.value = text
  document.body.appendChild(textarea)
  textarea.select()
  try {
    document.execCommand('copy')
  } catch {
    // Ignore clipboard errors in unsupported environments.
  }
  document.body.removeChild(textarea)
  return Promise.resolve()
}

async function copyDetailPrompt() {
  if (!detailItem.value) return
  try {
    await copyText(detailItem.value.prompt || command)
    detailStatus.value = '已复制，可粘贴给 AI Agent。'
  } catch {
    const field = document.querySelector('#prompt')
    field?.focus()
    field?.select()
    detailStatus.value = '浏览器未允许自动复制，请手动复制选中的文字。'
  }
}

function copyMainCommand() {
  if (!AGENT_FEATURES_ENABLED) return
  copyText(command)
}

const detailTitle = computed(() => detailItem.value?.title || '一键接入 AI')
const detailDesc = computed(() => detailItem.value?.desc || '将下方指令粘贴给 AI Agent，按提示接入 Ascend C 能力。')
const detailPrompt = computed(() => detailItem.value?.prompt || command)
const detailPromptLabel = computed(() => detailExample.value ? '使用首页指令接入后，可这样提问' : '复制给 AI Agent 的接入指令')
</script>

<template>
  <div id="top" class="asc-home">
    <a class="skip" href="#main">跳到正文</a>
    <header class="cann-nav" :class="{ 'is-scrolled': scrolled }">
      <div class="nav-shell">
        <a class="brand" href="#top">
          <img :src="cannLogo" width="58" height="21" alt="CANN">
          <span class="brand-name">Ascend C</span>
        </a>
        <nav id="home-nav" class="primary-nav" :class="{ open: navOpen }" aria-label="主导航">
          <a data-nav="home" href="#top" aria-current="page">首页</a>
          <a data-nav="guide" href="/guide/getting_started/ascend_c_overview_and_learning_path">Ascend C 算子开发指南</a>
          <a data-nav="api" href="/api/api_list">Ascend C API</a>
          <a class="mobile-source" href="https://gitcode.com/cann/asc-devkit/" target="_blank" rel="noopener">GitCode · asc-devkit</a>
        </nav>
        <div class="nav-tools">
          <div class="nav-search"><Search /></div>
          <button class="icon-btn theme" type="button" :aria-label="isDark ? '切换浅色模式' : '切换深色模式'" :title="isDark ? '切换浅色模式' : '切换深色模式'" @click="toggleTheme">
            <span v-html="iconSvg(isDark ? 'sun' : 'moon', 19)" />
          </button>
          <button class="icon-btn mobile-menu-trigger" type="button" :aria-expanded="navOpen" aria-label="展开导航" aria-controls="home-nav" @click="navOpen = !navOpen">
            <span v-html="iconSvg(navOpen ? 'close' : 'menu', 19)" />
          </button>
        </div>
      </div>
    </header>
    <main id="main">
    <div class="intro">
      <div class="container">
        <section id="home-prompt" class="hero" aria-labelledby="page-title">
          <div class="intro-copy">
            <h1 id="page-title">面向 AI Agent 的 Ascend C 知识底座</h1>
            <p><span>让 Agent 读懂 Ascend C，</span><span>调用算子开发能力，</span><span>完成编译、验证与性能调优。</span></p>
            <div class="actions">
              <button class="btn primary" type="button" :disabled="!AGENT_FEATURES_ENABLED" aria-disabled="true" title="暂未开放" @click="copyMainCommand">
                <span class="icon-slot" v-html="iconSvg('copy', 16)" />一键接入 AI
              </button>
              <a class="btn secondary" href="#home-docs">
                <span class="icon-slot" v-html="iconSvg('book', 16)" />阅读文档
              </a>
            </div>
          </div>
          <figure class="diagram">
            <img :src="isDark ? heroDark : heroLight" alt="AI Agent 通过 asc-harness 连接各项原子化能力" fetchpriority="high" width="1859" height="846">
            <figcaption aria-hidden="true"><span>AI Agent</span><span>asc-harness</span><span>原子化能力</span></figcaption>
          </figure>
        </section>

        <section id="modules" class="modules" aria-labelledby="module-title">
          <div class="module-lead">
            <div class="section-head">
              <h2 id="module-title">原子化能力模块</h2>
              <p>从知识查询到算子调优，按任务选择能力。</p>
            </div>
          </div>
          <div id="capabilities">
            <button
              v-for="(item, index) in capabilities"
              :key="item.title"
              class="cap"
              type="button"
              :disabled="index !== 0 || !KNOWLEDGE_QA_ENABLED"
              :aria-disabled="index !== 0 || !KNOWLEDGE_QA_ENABLED"
              aria-haspopup="dialog"
              @click="openDetail(index)"
            >
              <span class="cap-icon" :style="{ '--tint': item.color }" v-html="iconSvg(item.icon, 21)" />
              <b>{{ item.title }}</b><span class="desc">{{ item.desc }}</span>
              <span class="arrow" v-html="iconSvg('diagonal', 16)" />
            </button>
          </div>
        </section>
      </div>
    </div>

    <section id="home-docs" class="container section" aria-labelledby="doc-title">
      <div class="section-head">
        <h2 id="doc-title">开发者文档</h2>
        <p><span>选择 SIMD 或 SIMT 编程体系，</span><span>查看接口文档和 API 列表。</span></p>
      </div>
      <div class="api-groups">
        <section class="api-group simd" aria-labelledby="simd-title">
          <div class="group-name">
            <span class="group-icon" v-html="iconSvg('simd', 21)" />
            <h3 id="simd-title">SIMD 编程体系</h3>
            <span>规整向量化 · 数据并行</span>
          </div>
          <div class="api-cards">
            <article v-for="item in simdGroups" :key="item.title" class="api-card">
              <div class="api-heading"><h4>{{ item.title }}</h4><span>{{ item.lang }}</span></div>
              <p>{{ item.desc }}</p>
              <div class="tags"><span v-for="tag in item.tags" :key="tag">{{ tag }}</span></div>
              <div class="api-foot">
                <a class="link" :href="item.doc">接口文档<span class="icon-slot" v-html="iconSvg('right', 14)" /></a>
                <a class="link" :href="item.list">API 列表<span class="icon-slot" v-html="iconSvg('right', 14)" /></a>
              </div>
            </article>
          </div>
        </section>
        <section class="api-group simt" aria-labelledby="simt-title">
          <div class="group-name">
            <span class="group-icon" v-html="iconSvg('simt', 21)" />
            <h3 id="simt-title">SIMT 编程体系</h3>
            <span>不规则计算 · 线程并行</span>
          </div>
          <div class="api-cards">
            <article v-for="item in simtGroups" :key="item.title" class="api-card">
              <div class="api-heading"><h4>{{ item.title }}</h4><span>{{ item.lang }}</span></div>
              <p>{{ item.desc }}</p>
              <div class="tags"><span v-for="tag in item.tags" :key="tag">{{ tag }}</span></div>
              <div class="api-foot">
                <a class="link" :href="item.doc">接口文档<span class="icon-slot" v-html="iconSvg('right', 14)" /></a>
                <a class="link" :href="item.list">API 列表<span class="icon-slot" v-html="iconSvg('right', 14)" /></a>
              </div>
            </article>
          </div>
        </section>
      </div>
    </section>

    <section id="resources" class="container section" aria-labelledby="resources-title">
      <div class="section-head">
        <h2 id="resources-title">从入门到调优</h2>
        <p><span>搭建环境，编写第一个算子，</span><span>再学习性能分析与跨代迁移。</span></p>
      </div>
      <div class="resources">
        <a v-for="item in resources" :key="item.title" class="resource" :href="item.path">
          <h3>{{ item.title }}</h3>
          <p>{{ item.desc }}</p>
          <span class="arrow" v-html="iconSvg('diagonal', 16)" />
        </a>
      </div>
    </section>
    </main>

    <footer class="asc-footer">
      <div class="container footer-wrap">
        <p>文档源自 <a href="https://gitcode.com/cann/asc-devkit/" target="_blank" rel="noopener">asc-devkit</a> 的 master 分支，持续更新，仅供预览和参考。稳定及商用资料请查阅 <a href="https://www.hiascend.com/zh/document" target="_blank" rel="noopener">昇腾社区</a>。</p>
      </div>
    </footer>

    <dialog ref="detailEl" class="detail" aria-labelledby="detail-title" @cancel.prevent="closeDetail" @click.self="closeDetail">
      <div class="detail-head">
        <h2 id="detail-title">{{ detailTitle }}</h2>
        <button class="icon-btn" type="button" aria-label="关闭" @click="closeDetail">
          <span class="icon-slot" v-html="iconSvg('close', 19)" />
        </button>
      </div>
      <p>{{ detailDesc }}</p>
      <div id="prompt-block">
        <label id="prompt-label" for="prompt">{{ detailPromptLabel }}</label>
        <textarea id="prompt" rows="3" readonly spellcheck="false" :value="detailPrompt" />
      </div>
      <div class="detail-actions">
        <button class="btn primary" type="button" @click="copyDetailPrompt">
          <span class="icon-slot" v-html="iconSvg('copy', 16)" />{{ detailExample ? '复制示例' : '复制指令' }}
        </button>
      </div>
      <div class="status" role="status">{{ detailStatus }}</div>
    </dialog>
  </div>
</template>

<style scoped>
.asc-home {
  --font: "HarmonyOS Sans SC", "Noto Sans SC", "PingFang SC", "Hiragino Sans GB", "Microsoft YaHei", Arial, sans-serif;
  --page: 18px;
  --section: 16px;
  --card: 14px;
  --copy: 12px;
  --bg: #f9f9f9;
  --surface: #fff;
  --ink: #191919;
  --text: #595959;
  --soft: #737780;
  --brand: #c7000b;
  --link: #0877ff;
  --primary: #191919;
  --on-primary: #fff;
  --soft-bg: #f4f5f8;
  --hover: #f1f5ff;
  --line: rgb(25 25 25 / 8%);
  --border: rgb(25 25 25 / 13%);
  --shadow: 0 2px 14px rgb(39 44 79 / 3.5%);
  --hover-shadow: 0 12px 32px rgb(35 43 79 / 8%);
  --width: min(1492px, calc(100% - 48px));
  --gap: 14px;
  background: var(--bg);
  color: var(--ink);
  font: 400 var(--copy) / 22px var(--font);
  letter-spacing: 0.14px;
  -webkit-font-smoothing: antialiased;
}

html.dark .asc-home {
  --bg: #13151b;
  --surface: #20232b;
  --ink: #f1f2f5;
  --text: #b7bdca;
  --soft: #a2abbd;
  --brand: #ff7b83;
  --link: #83b9ff;
  --primary: #f6f7fb;
  --on-primary: #1c1f26;
  --soft-bg: #2d303c;
  --hover: #283654;
  --line: #ffffff19;
  --border: #ffffff33;
  --shadow: 0 2px 12px #0001;
  --hover-shadow: 0 14px 34px #0003;
}

@media (min-width: 1920px) {
  .asc-home {
    --page: 24px;
    --section: 20px;
    --card: 16px;
    --copy: 14px;
  }
}

.asc-home :deep(*) {
  box-sizing: border-box;
}

.asc-home :deep(:where(h1, h2, h3, h4, p, figure)) {
  margin: 0;
}

.asc-home :deep(:where(button, input, textarea)) {
  color: inherit;
  font: inherit;
  border: 0;
  padding: 0;
  background: none;
}

.asc-home :deep(:where(a)) {
  color: inherit;
  text-decoration: none;
}

.asc-home :deep(:where(a, button)) {
  -webkit-tap-highlight-color: transparent;
  cursor: pointer;
}

.asc-home :deep(:where(button:active)) {
  transform: translateY(1px);
}

.asc-home :deep(:where(h1)) { font: 700 var(--page) / 32px var(--font); }
.asc-home :deep(:where(h2)) { font: 700 var(--section) / 1.55 var(--font); }
.asc-home :deep(:where(h3, h4)) { font: 600 var(--card) / 24px var(--font); }
.asc-home :deep(:where(p)) { color: var(--text); text-wrap: pretty; }

.asc-home :deep(.icon-slot) {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  flex: none;
  line-height: 0;
}

.asc-home :deep(.icon-slot svg) {
  display: block;
}


.asc-home {
  --nav-height: 48px;
  --nav-name-size: 18px;
  --nav-icon-size: 16px;
  --nav-icon-gap: 6px;
  --nav-ink: #3b3e55;
  --nav-ink-strong: #252b3a;
  --nav-title: #000;
  --nav-surface: #fff;
  --nav-divider: rgb(0 0 0 / 10%);
  --nav-border: rgb(0 0 0 / 25%);
  --nav-muted: rgb(0 0 0 / 40%);
  --nav-line: #e0e3ea;
}

html.dark .asc-home {
  --nav-ink: #e6e8f7;
  --nav-ink-strong: var(--nav-ink);
  --nav-title: #fff;
  --nav-surface: #20232b;
  --nav-divider: #ffffff38;
  --nav-border: #ffffff52;
  --nav-muted: #bac0cf;
  --nav-line: #ffffff24;
}

@media (min-width: 1920px) {
  .asc-home {
    --nav-height: 64px;
    --nav-name-size: 20px;
    --nav-icon-size: 18px;
    --nav-icon-gap: 8px;
  }
}

.skip {
  position: fixed;
  z-index: 90;
  left: 15px;
  top: -120px;
  background: var(--surface);
  padding: 10px 16px;
}

.skip:focus {
  top: 12px;
}

.cann-nav {
  position: sticky;
  inset-block-start: 0;
  z-index: 80;
  height: var(--nav-height);
  background: transparent;
  letter-spacing: normal;
  white-space: nowrap;
}

.cann-nav.is-scrolled,
.cann-nav:has(.primary-nav.open) {
  background: var(--nav-surface);
}

.cann-nav.is-scrolled {
  box-shadow: 0 1px 0 var(--nav-line);
}

.cann-nav .nav-shell {
  display: flex;
  align-items: center;
  height: 100%;
  padding-inline: 60px;
  column-gap: 48px;
}

.cann-nav .brand {
  display: flex;
  align-items: center;
  color: var(--nav-title);
  font: 550 var(--nav-name-size) / 28px var(--font);
}

.cann-nav .brand img {
  display: block;
  width: 54px;
  height: auto;
  margin-inline: 2px;
}

.cann-nav .brand-name {
  display: flex;
  align-items: center;
}

.cann-nav .brand-name::before {
  display: block;
  content: "";
  width: 1px;
  height: 16px;
  margin: 0 16px 0 14px;
  background: var(--nav-divider);
}

.cann-nav .primary-nav {
  display: flex;
  align-self: stretch;
  gap: clamp(14px, 6vw - 54px, 30px);
}

.cann-nav .primary-nav a {
  position: relative;
  display: inline-flex;
  align-items: center;
  gap: var(--nav-icon-gap);
  color: var(--nav-ink);
  font: 600 14px / 22px var(--font);
}

.cann-nav .primary-nav a[aria-current] {
  color: var(--nav-ink-strong);
}

@media (hover: hover) {
  .cann-nav .primary-nav a[data-nav]:hover {
    color: var(--nav-ink-strong);
  }
}

.cann-nav [data-nav]::before {
  content: "";
  flex: none;
  width: var(--nav-icon-size);
  height: var(--nav-icon-size);
  background: center / contain no-repeat;
}

.cann-nav [data-nav="home"]::before { background-image: url("./home-assets/nav/home.svg"); }
.cann-nav [data-nav="home"]:is(:hover, :focus-visible, [aria-current])::before { background-image: url("./home-assets/nav/home-active.svg"); }
.cann-nav [data-nav="guide"]::before { background-image: url("./home-assets/nav/guide.svg"); }
.cann-nav [data-nav="guide"]:is(:hover, :focus-visible, [aria-current])::before { background-image: url("./home-assets/nav/guide-active.svg"); }
.cann-nav [data-nav="api"]::before { background-image: url("./home-assets/nav/api.svg"); }
.cann-nav [data-nav="api"]:is(:hover, :focus-visible, [aria-current])::before { background-image: url("./home-assets/nav/api-active.svg"); }

.cann-nav [data-nav][aria-current]::after {
  content: "";
  position: absolute;
  inset: auto 0 0;
  height: 2px;
  border-radius: 0;
  background: currentColor;
}

.cann-nav .nav-tools {
  margin-left: auto;
  display: flex;
  align-items: center;
  gap: 20px;
}

.cann-nav .nav-tools .icon-btn {
  width: 34px;
  height: 34px;
  padding: 0;
  border: 0;
  border-radius: 50%;
  display: inline-flex;
  align-items: center;
  justify-content: center;
  color: var(--nav-title);
  background: none;
}

.cann-nav .nav-tools .icon-btn:hover {
  background: var(--nav-divider);
}

.cann-nav .nav-tools .icon-slot svg {
  width: 19px;
  height: 19px;
}

.cann-nav .nav-tools .mobile-menu-trigger,
.cann-nav .primary-nav .mobile-source {
  display: none;
}

.nav-search {
  display: flex;
  align-items: center;
}

.nav-search :deep(.blog-search) {
  display: flex;
}

.nav-search :deep(.blog-search .nav-search-btn-wait) {
  display: inline-flex;
  align-items: center;
  gap: 7px;
  width: auto;
  min-width: 148px;
  height: 36px;
  padding: 0 12px;
  border: 0;
  border-radius: 999px;
  background: var(--soft-bg);
  color: var(--ink);
  font: 500 13px / 1 var(--font);
  cursor: pointer;
  transition: background 0.18s, color 0.18s, box-shadow 0.18s;
}

.nav-search :deep(.blog-search .nav-search-btn-wait > span:first-child) {
  display: inline-flex;
  align-items: center;
}

.nav-search :deep(.blog-search .nav-search-btn-wait svg) {
  width: 15px;
  height: 15px;
}

.nav-search :deep(.blog-search .nav-search-btn-wait:hover) {
  background: var(--surface);
  color: var(--brand);
  box-shadow: inset 0 0 0 1px var(--brand);
}

.nav-search :deep(.blog-search .search-tip) {
  color: currentColor;
}

.nav-search :deep(.blog-search .metaKey) {
  margin-left: auto;
  padding: 1px 6px;
  border: 1px solid var(--line);
  border-radius: 4px;
  background: var(--surface);
  color: var(--soft);
  font: 400 11.5px / 1.4 var(--font);
}

@media (max-width: 1759px) {
  .cann-nav .nav-shell { padding-inline: 40px; }
}

@media (max-width: 1279px) {
  .cann-nav .nav-shell { padding-inline: 20px; }
}

@media (max-width: 1080px) {
  .cann-nav .nav-tools { gap: 10px; }
  .nav-search :deep(.blog-search .search-tip),
  .nav-search :deep(.blog-search .metaKey) { display: none; }
  .nav-search :deep(.blog-search .nav-search-btn-wait) {
    width: 34px;
    min-width: 0;
    height: 34px;
    padding: 0;
    justify-content: center;
  }
  .nav-search :deep(.blog-search .nav-search-btn-wait svg) { width: 19px; height: 19px; }
}

@media (max-width: 900px) {
  .cann-nav .nav-shell { padding-inline: 16px; gap: 8px; }
  .cann-nav .nav-tools .mobile-menu-trigger { display: inline-flex; }
  .cann-nav .primary-nav {
    display: none;
    position: absolute;
    inset: 100% 0 auto;
    padding: 6px 16px 14px;
    background: var(--nav-surface);
    box-shadow: 0 10px 18px #2027420a;
    max-height: calc(100dvh - var(--nav-height));
    overflow-y: auto;
  }
  .cann-nav .primary-nav.open { display: block; }
  .cann-nav .primary-nav a,
  .cann-nav .primary-nav .mobile-source {
    display: flex;
    width: fit-content;
    min-height: 44px;
  }
}

@media (max-width: 540px) {
  .cann-nav .nav-shell { padding-inline: 12px 4px; }
  .cann-nav .brand img { width: 46px; }
  .cann-nav .brand-name::before { margin-inline: 8px; }
  .cann-nav .nav-tools { gap: clamp(0px, 10vw - 32px, 6px); }
}

.container {
  width: var(--width);
  margin-inline: auto;
}

.link {
  color: var(--link);
  font-weight: 500;
  text-underline-offset: 3px;
  display: inline-flex;
  align-items: center;
  gap: 4px;
}

.link:hover {
  text-decoration: underline;
}

.actions, .btn, .group-name, .api-heading, .api-foot, .detail-head, .detail-actions {
  display: flex;
  align-items: center;
}

.intro {
  position: relative;
  isolation: isolate;
}

.intro::before {
  content: "";
  pointer-events: none;
  position: absolute;
  inset: 0 0 auto;
  height: 610px;
  z-index: -2;
  background: url("./home-assets/hero-pastel.png") center -420px / max(2556px, 100%) auto no-repeat;
  mask-image: linear-gradient(#000 31%, transparent 92%);
}

.intro::after {
  content: "";
  position: absolute;
  z-index: -1;
  inset: 0 0 auto;
  height: 375px;
  pointer-events: none;
  background-image: radial-gradient(circle, rgb(255 255 255 / 94%) 1px, transparent 1.3px);
  background-size: 18px 18px;
  mask-image: radial-gradient(ellipse 49% 70% at 74% 30%, #000, transparent);
}

.cann-nav + main .intro::before {
  top: calc(-1 * var(--nav-height));
  height: calc(610px + var(--nav-height));
  background-position-y: calc(-420px + var(--nav-height));
  mask-image: linear-gradient(#000 calc(189px + var(--nav-height)), transparent calc(561px + var(--nav-height)));
}

.cann-nav + main .intro::after {
  top: calc(-1 * var(--nav-height));
  height: calc(375px + var(--nav-height));
  background-position-y: var(--nav-height);
}

.hero {
  display: grid;
  grid-template-columns: 1.04fr 1fr;
  min-height: 342px;
  align-items: center;
  padding: 34px clamp(22px, 4.2vw, 82px) 32px;
  gap: 36px;
}

.intro-copy p {
  margin-top: 12px;
  font: 400 var(--card) / 24px var(--font);
  text-wrap: balance;
}

.intro-copy p span,
.section-head p span {
  display: inline-block;
  max-width: 100%;
}

.actions {
  gap: 14px;
  flex-wrap: wrap;
  margin-top: 24px;
}

.btn {
  display: inline-flex;
  justify-content: center;
  gap: 8px;
  white-space: nowrap;
  min-height: 38px;
  padding: 0 16px;
  font: 500 var(--card) / 24px var(--font);
  border-radius: 4px;
  border: 1px solid transparent;
  transition: background 0.18s, box-shadow 0.18s, transform 0.18s;
}

.primary {
  background: var(--primary);
  color: var(--on-primary);
}

.secondary {
  background: color-mix(in srgb, var(--surface) 78%, transparent);
  border-color: var(--border);
}

.btn:hover {
  transform: translateY(-1px);
  box-shadow: 0 6px 14px rgb(25 25 51 / 8%);
}

.btn:active {
  transform: translateY(0);
}

.primary:hover {
  background: color-mix(in srgb, var(--primary) 90%, var(--on-primary));
}

.secondary:hover {
  border-color: var(--soft);
  background: var(--surface);
}

.btn:disabled {
  cursor: not-allowed;
  opacity: 0.55;
}

.btn:disabled:hover {
  transform: none;
  box-shadow: none;
}

.diagram {
  width: min(100%, 555px);
  justify-self: center;
  position: relative;
  margin: auto;
  pointer-events: none;
}

.diagram img {
  display: block;
  width: 100%;
  height: auto;
  filter: drop-shadow(0 14px 14px rgb(84 101 181 / 10%));
}

.diagram figcaption {
  display: grid;
  grid-template-columns: 18% 53% 29%;
  font: 500 12px / 20px var(--font);
  color: var(--text);
  text-align: center;
  margin: 5px 0 0;
}

.diagram figcaption span:last-child {
  padding-left: 12%;
}

.section {
  margin-top: 66px;
}

.section-head {
  text-align: center;
  margin: 0 auto 20px;
}

.section-head p {
  margin: 6px auto 0;
  max-width: 850px;
}

.modules {
  margin-top: 18px;
}

#capabilities {
  display: grid;
  grid-template-columns: repeat(6, minmax(0, 1fr));
  gap: var(--gap);
}

.cap {
  position: relative;
  min-width: 0;
  display: flex;
  align-items: flex-start;
  flex-direction: column;
  text-align: left;
  padding: 20px 20px 19px;
  border-radius: 12px;
  background: var(--surface);
  box-shadow: var(--shadow);
  transition: transform 0.18s, box-shadow 0.18s;
}

.cap-icon {
  display: grid;
  place-items: center;
  flex-shrink: 0;
  color: var(--tint);
  background: color-mix(in srgb, var(--tint) 10%, var(--surface));
  border-radius: 11px;
  width: 38px;
  height: 38px;
}

.cap b {
  font: 600 var(--card) / 24px var(--font);
  margin-top: 13px;
}

.cap .desc {
  color: var(--text);
  margin-top: 5px;
  text-wrap: pretty;
}

.arrow {
  position: absolute;
  right: 18px;
  top: 21px;
  color: var(--soft);
  opacity: 0.66;
  transition: opacity 0.18s, transform 0.18s;
}

@media (hover: hover) {
  .cap:hover, .resource:hover {
    transform: translateY(-3px);
    box-shadow: var(--hover-shadow);
  }
  .cap:hover .arrow, .resource:hover .arrow {
    opacity: 1;
    transform: translate(2px, -2px);
  }
}

.cap:disabled {
  cursor: not-allowed;
  opacity: 0.55;
}

.cap:disabled:hover {
  transform: none;
  box-shadow: var(--shadow);
}

.cap:disabled .arrow,
.cap:disabled:hover .arrow {
  opacity: 0.25;
  transform: none;
}

.api-groups {
  display: grid;
  grid-template-columns: minmax(0, 3fr) minmax(0, 1fr);
  gap: var(--gap);
}

.api-group {
  display: grid;
  grid-row: span 2;
  grid-template-rows: subgrid;
  gap: 14px;
  padding: 16px 14px 14px;
  border-radius: 16px;
}

.simd {
  --tint: #4667d2;
  background: linear-gradient(118deg, #e7efff, #eef1fe);
}

.simt {
  --tint: #8556cc;
  background: linear-gradient(118deg, #efeafe, #f3efff);
}

.group-name {
  gap: 10px;
  margin-left: 6px;
  flex-wrap: wrap;
  align-content: center;
}

.group-name .group-icon {
  display: inline-flex;
  color: var(--tint);
}

.group-name span:last-child {
  font-size: 12px;
  line-height: 18px;
  color: var(--text);
  margin-left: 4px;
}

.api-cards {
  display: grid;
  gap: var(--gap);
}

.simd .api-cards {
  grid-template-columns: repeat(3, minmax(0, 1fr));
}

.api-card {
  background: var(--surface);
  display: flex;
  flex-direction: column;
  padding: 21px 23px 20px;
  border-radius: 12px;
  min-width: 0;
}

.api-heading {
  gap: 10px;
}

.api-heading span {
  color: var(--tint);
  background: color-mix(in srgb, var(--tint) 10%, var(--surface));
  font: 500 12px / 18px var(--font);
  padding: 1px 7px;
  border-radius: 5px;
}

.api-card p {
  margin: 10px 0 16px;
  flex: 1;
  overflow-wrap: anywhere;
}

.tags {
  display: flex;
  align-items: center;
  flex-wrap: wrap;
  gap: 6px;
  margin-bottom: 18px;
  color: var(--text);
}

.tags span {
  padding: 3px 9px;
  border-radius: 20px;
  background: var(--soft-bg);
  font: 400 12px / 18px var(--font);
}

.api-foot {
  gap: 20px;
  border-top: 1px solid var(--line);
  padding-top: 14px;
  flex-wrap: wrap;
}

.resources {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: var(--gap);
}

.resource {
  position: relative;
  padding: 24px 50px 24px 24px;
  background: var(--surface);
  isolation: isolate;
  border-radius: 12px;
  transition: transform 0.18s, box-shadow 0.18s;
  box-shadow: var(--shadow);
}

.resource::before {
  content: "";
  position: absolute;
  z-index: -1;
  inset: 0;
  background: var(--art) center right / cover no-repeat;
  border-radius: inherit;
}

.resource:nth-child(1) { --art: url("./home-assets/teaching-1.png"); }
.resource:nth-child(2) { --art: url("./home-assets/teaching-2.png"); }
.resource:nth-child(3) { --art: url("./home-assets/teaching-3.png"); }
.resource:nth-child(4) { --art: url("./home-assets/teaching-4.png"); }
.resource:nth-child(5) { --art: url("./home-assets/teaching-5.png"); }
.resource:nth-child(6) { --art: url("./home-assets/teaching-6.png"); }

.resource p {
  margin-top: 8px;
}

.resource .arrow {
  right: 24px;
  top: 27px;
}

html.dark .intro::before {
  opacity: 0.17;
  filter: saturate(1.5);
}

html.dark .intro::after {
  opacity: 0.17;
}

html.dark .resource::before {
  opacity: 0.09;
}

html.dark .api-group {
  background: #272e41;
  border-color: var(--line);
}

html.dark .simt {
  background: #312a45;
  --tint: #be9dff;
}

html.dark .simd {
  --tint: #8faeff;
}

html.dark .cap-icon {
  color: color-mix(in srgb, var(--tint) 55%, white);
}

.asc-footer {
  margin-top: 72px;
  border-top: 1px solid var(--line);
}

.footer-wrap {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
  padding-block: 27px;
  font-size: 12px;
}

.footer-wrap a {
  color: var(--link);
  font-weight: 500;
  text-underline-offset: 3px;
  display: inline-flex;
  align-items: center;
  gap: 4px;
  white-space: nowrap;
}

.footer-wrap a:hover {
  text-decoration: underline;
}

@media (max-width: 900px) {
  .footer-wrap {
    align-items: flex-start;
    flex-direction: column;
  }
}

@media (max-width: 720px) {
  .asc-footer {
    margin-top: 40px;
  }
}

.detail {
  width: 510px;
  max-width: calc(100vw - 28px);
  max-height: 86dvh;
  padding: 24px 28px 28px;
  border: 0;
  border-radius: 16px;
  box-shadow: 0 20px 90px rgb(32 36 58 / 20%);
  color: var(--ink);
  background: var(--surface);
}

.detail::backdrop {
  background: rgb(19 24 41 / 27%);
  backdrop-filter: blur(5px);
}

.detail-head {
  justify-content: space-between;
  gap: 12px;
  margin-bottom: 8px;
}

.icon-btn {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  width: 34px;
  height: 34px;
  margin-right: -8px;
  border-radius: 50%;
}

.icon-btn:hover {
  background: var(--soft-bg);
}

#prompt-block {
  margin-top: 20px;
  border-radius: 12px;
  padding: 16px 18px;
  background: var(--soft-bg);
}

#prompt-block label {
  color: var(--text);
  font-size: 12px;
}

#prompt {
  margin-top: 6px;
  display: block;
  font: 400 var(--card) / 24px var(--font);
  width: 100%;
  resize: vertical;
  min-height: 72px;
}

.detail-actions {
  margin-top: 22px;
  justify-content: flex-end;
  gap: 12px;
  flex-wrap: wrap;
}

.status:not(:empty) {
  text-align: right;
  margin-top: 12px;
  color: var(--text);
}

@media (max-width: 1250px) {
  .asc-home {
    --gap: 12px;
  }
  .cap {
    padding: 17px;
  }
  .api-card {
    padding: 18px;
  }
  .api-group {
    padding: 14px 12px 12px;
  }
  .group-name {
    gap: 4px 8px;
  }
  .group-name span:last-child {
    flex-basis: 100%;
    margin-left: 29px;
  }
}

@media (max-width: 1150px) {
  #capabilities {
    grid-template-columns: repeat(3, minmax(0, 1fr));
  }
  .cap {
    padding: 18px 20px;
  }
  .hero {
    padding-inline: 2vw;
    min-height: 306px;
  }
  .api-foot {
    gap: 12px;
  }
  .api-card {
    padding: 16px;
  }
  .group-name span:last-child {
    margin: 0;
  }
}

@media (max-width: 1030px) {
  .api-groups {
    grid-template-columns: minmax(0, 1fr);
  }
  .api-group {
    display: block;
  }
  .group-name {
    margin: 0 0 12px 4px;
    gap: 10px;
  }
  .group-name span:last-child {
    flex-basis: auto;
  }
  .simt .api-card {
    display: grid;
    grid-template-columns: minmax(0, 2fr) minmax(0, 1fr);
    gap: 10px 18px;
  }
  .simt .api-card p {
    grid-column: 1;
    grid-row: 2;
    margin: 0;
  }
  .simt .tags {
    margin: 0;
    justify-content: flex-end;
  }
  .simt .api-foot {
    justify-content: flex-end;
    padding: 0;
    border: 0;
  }
}

@media (max-width: 900px) {
  .asc-home {
    --width: calc(100% - 36px);
  }
  .hero {
    min-height: 276px;
    gap: 14px;
    padding-inline: 0;
  }
  .resources {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }
  .section {
    margin-top: 44px;
  }
}

@media (max-width: 720px) {
  .hero {
    grid-template-columns: 1fr;
    padding: 32px 0 12px;
    gap: 24px;
  }
  .intro-copy {
    text-align: center;
  }
  .intro-copy p {
    max-width: 510px;
    margin: 9px auto 0;
  }
  .actions {
    justify-content: center;
    margin-top: 16px;
  }
  .diagram {
    width: min(85%, 350px);
  }
  .diagram figcaption {
    margin-top: 3px;
  }
  .intro::after {
    mask-image: radial-gradient(ellipse 70% 55% at 50% 75%, #000, transparent);
  }
  .intro::before {
    background-size: 1550px auto;
    background-position: center -195px;
  }
  .cann-nav + main .intro::before {
    background-position-y: calc(-195px + var(--nav-height));
  }
  #capabilities {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }
  .simd .api-cards, .resources {
    grid-template-columns: minmax(0, 1fr);
  }
  .simt .api-card {
    display: flex;
  }
  .simt .tags, .simt .api-foot {
    justify-content: flex-start;
  }
  .api-card, .simt .api-card {
    padding: 18px;
    gap: 10px;
  }
  .api-card p, .tags {
    margin: 0;
  }
  .api-foot, .simt .api-foot {
    gap: 24px;
    border-top: 1px solid var(--line);
    padding-top: 12px;
    margin-top: 4px;
  }
  .section-head {
    margin-bottom: 16px;
  }
  .section-head p {
    text-wrap: balance;
  }
  .resource {
    padding: 22px 44px 22px 20px;
  }
  .resource .arrow {
    right: 17px;
    top: 25px;
  }
}

@media (max-width: 540px) {
  .asc-home {
    --gap: 10px;
    --width: calc(100% - 28px);
  }
  .cap {
    padding: 16px;
  }
  .cap b {
    margin-top: 8px;
  }
  .cap .desc {
    margin-top: 4px;
  }
  .cap-icon {
    width: 32px;
    height: 32px;
    border-radius: 9px;
  }
  .arrow {
    top: 20px;
    right: 14px;
  }
  .actions {
    gap: 10px;
  }
  .btn {
    padding: 0 13px;
  }
  .group-name {
    gap: 7px;
  }
  .group-name span:last-child {
    margin-left: auto;
  }
  .detail {
    padding: 18px;
  }
}

@media (max-width: 360px) {
  .diagram {
    width: 100%;
  }
  .group-name span:last-child {
    flex-basis: 100%;
    margin-left: 28px;
  }
  .group-name {
    gap: 3px 7px;
  }
  .cap {
    padding: 12px;
  }
  .actions .btn {
    padding: 0 10px;
  }
}

@media (prefers-reduced-motion: reduce) {
  .asc-home :deep(*),
  .asc-home :deep(*::before),
  .asc-home :deep(*::after) {
    transition: none !important;
  }
}
</style>
