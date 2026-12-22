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
import { onMounted, onUnmounted, ref } from 'vue'

const AGENT_FEATURES_ENABLED = false
const MAIN_CMD = '阅读 https://asc.gitcode.com/README.md，接入 Ascend C 能力，帮我开发验证算子。'

const modules = [
  {
    key: 'qa',
    title: '知识问答',
    desc: '查询 Ascend C API 规格、硬件限制与报错排查信息。',
    detail: '面向 Ascend C API 规格、硬件限制与报错排查的结构化检索问答入口，可按需接入只读 QA 服务。',
    command: '阅读 https://asc.gitcode.com/README.md，仅接入 Ascend C 知识问答能力，帮我查询接口规格与参数约束。',
  },
  {
    key: 'skills',
    title: '原子 Skills',
    desc: '按算子设计、编码、精度比对和调优场景调用技能包。',
    detail: '按算子设计、核函数编码、精度比对与性能调优拆分的独立技能包，支持按场景单选调用。',
    command: '阅读 https://asc.gitcode.com/README.md，按当前算子任务按需加载对应的 Ascend C 原子 Skills。',
  },
  {
    key: 'facts',
    title: '事实卡',
    desc: '核对架构、数据类型和 API 约束，减少实现偏差。',
    detail: '覆盖昇腾 NPU 架构、指令约束、数据类型与头文件注释增强的客观事实卡片，减少模型幻觉。',
    command: '阅读 https://asc.gitcode.com/README.md，加载目标昇腾芯片对应的 Ascend C 事实卡进行约束核对。',
  },
  {
    key: 'kb',
    title: '知识库',
    desc: '检索经过分域治理的 CANNBot Ascend C 领域知识索引。',
    detail: '接入经过分域治理的 CANNBot Ascend C 领域知识索引，避免全量无域检索带来的上下文过载。',
    command: '阅读 https://asc.gitcode.com/README.md，按 Ascend C 领域索引检索相关 API 与实践知识卡。',
  },
  {
    key: 'samples',
    title: '算子样例',
    desc: '参考 Vector、Cube 算子工程结构、Tiling 和验证脚本。',
    detail: '覆盖典型 Vector / Cube 算子的工程结构、Tiling 与编译验证样例，协助 Agent 快速对齐工程规范。',
    command: '阅读 https://asc.gitcode.com/README.md，参考同类 Ascend C 算子样例搭建工程与验证脚本。',
  },
  {
    key: 'tools',
    title: '审计与工具',
    desc: '完成编译检查、精度比对、性能采集和静态规则审计。',
    detail: '提供编译检查、精度比对、性能采集与静态规则审计工具契约，形成开发—验证闭环。',
    command: '阅读 https://asc.gitcode.com/README.md，使用配套编译、精度验证与性能审计工具完成算子验收。',
  },
]

const modal = ref(null)
const copied = ref(false)
const toast = ref('')

let copyTimer = null
let toastTimer = null

function showToast(message) {
  toast.value = message
  clearTimeout(toastTimer)
  toastTimer = setTimeout(() => {
    toast.value = ''
  }, 1800)
}

function copyText(text) {
  if (navigator.clipboard && navigator.clipboard.writeText) {
    navigator.clipboard.writeText(text).catch(() => fallbackCopy(text))
    return
  }
  fallbackCopy(text)
}

function fallbackCopy(text) {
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
}

function copyMainCommand() {
  if (!AGENT_FEATURES_ENABLED) return
  copyText(MAIN_CMD)
  copied.value = true
  showToast('已复制一键接入指令，可直接粘贴给 AI Agent')
  clearTimeout(copyTimer)
  copyTimer = setTimeout(() => {
    copied.value = false
  }, 1600)
}

function openModule(module) {
  if (!AGENT_FEATURES_ENABLED) return
  modal.value = module
}

function closeModal() {
  modal.value = null
}

function copyModalCommand() {
  if (!modal.value) return
  const title = modal.value.title
  copyText(modal.value.command)
  showToast(`已复制「${title}」接入指令`)
  closeModal()
}

function onKeydown(event) {
  if (event.key === 'Escape') closeModal()
}

onMounted(() => document.addEventListener('keydown', onKeydown))
onUnmounted(() => {
  document.removeEventListener('keydown', onKeydown)
  clearTimeout(copyTimer)
  clearTimeout(toastTimer)
})
</script>

<template>
  <div class="home-agent">
    <section id="home-prompt" class="home-agent-prompt" aria-label="一键接入 AI 指令">
      <div class="home-agent-prompt__bar" :class="{ 'is-flash': copied }">
        <div class="home-agent-prompt__left">
          <span class="home-agent-prompt__icon" aria-hidden="true">
            <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">
              <polyline points="4 17 10 11 4 5" />
              <line x1="12" y1="19" x2="20" y2="19" />
            </svg>
          </span>
          <div class="home-agent-prompt__text">
            阅读 <span class="home-agent-prompt__url">https://asc.gitcode.com/README.md</span>，接入 Ascend C 能力，帮我开发验证算子。
          </div>
        </div>
        <button class="home-agent-copy" :class="{ 'is-copied': copied }" type="button" :disabled="!AGENT_FEATURES_ENABLED" @click="copyMainCommand">
          <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
            <rect x="9" y="9" width="13" height="13" rx="2" />
            <path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1" />
          </svg>
          <span>{{ copied ? '已复制' : '复制指令' }}</span>
        </button>
      </div>
    </section>

    <section class="home-agent-modules" aria-label="原子化能力模块">
      <h2>原子化能力模块</h2>
      <p>将知识问答、原子 Skills、事实卡、知识库、算子样例和审计与工具拆分为 Agent 可调用的独立能力。</p>
      <div class="home-agent-grid">
        <button v-for="module in modules" :key="module.key" class="home-agent-card" type="button" :disabled="!AGENT_FEATURES_ENABLED" @click="openModule(module)">
          <svg class="home-agent-card__icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
            <template v-if="module.key === 'qa'">
              <path d="M21 15a2 2 0 0 1-2 2H7l-4 4V5a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2z" />
              <path d="M8 9h8M8 13h5" />
            </template>
            <template v-else-if="module.key === 'skills'">
              <polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2" />
            </template>
            <template v-else-if="module.key === 'facts'">
              <rect x="3" y="4" width="18" height="16" rx="2.5" />
              <line x1="7.5" y1="9.5" x2="16.5" y2="9.5" />
              <line x1="7.5" y1="14" x2="13.5" y2="14" />
            </template>
            <template v-else-if="module.key === 'kb'">
              <ellipse cx="12" cy="5" rx="8" ry="3" />
              <path d="M4 5v14c0 1.66 3.58 3 8 3s8-1.34 8-3V5" />
              <path d="M4 12c0 1.66 3.58 3 8 3s8-1.34 8-3" />
            </template>
            <template v-else-if="module.key === 'samples'">
              <polyline points="16 18 22 12 16 6" />
              <polyline points="8 6 2 12 8 18" />
            </template>
            <template v-else>
              <path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z" />
              <path d="M9 12l2 2 4-4" />
            </template>
          </svg>
          <b>{{ module.title }}</b>
          <small>{{ module.desc }}</small>
        </button>
      </div>
    </section>

    <div v-if="modal" class="home-agent-modal" role="dialog" aria-modal="true" :aria-label="modal.title" @click.self="closeModal">
      <div class="home-agent-modal__card">
        <div class="home-agent-modal__head">
          <h2>{{ modal.title }}</h2>
          <button class="home-agent-modal__close" type="button" aria-label="关闭" @click="closeModal">×</button>
        </div>
        <p class="home-agent-modal__desc">{{ modal.detail }}</p>
        <code class="home-agent-modal__command">{{ modal.command }}</code>
        <div class="home-agent-modal__actions">
          <button class="home-agent-modal__btn home-agent-modal__btn--ghost" type="button" @click="closeModal">关闭</button>
          <button class="home-agent-modal__btn home-agent-modal__btn--primary" type="button" @click="copyModalCommand">复制该模块接入指令</button>
        </div>
      </div>
    </div>

    <div class="home-agent-toast" :class="{ 'is-show': toast }" role="status">{{ toast }}</div>
  </div>
</template>

<style scoped>
.home-agent {
  --ha-surface: #ffffff;
  --ha-surface-soft: #f8fafc;
  --ha-text: #0f172a;
  --ha-text-2: #334155;
  --ha-muted: #64748b;
  --ha-border: #e2e8f0;
  --ha-border-strong: #cbd5e1;
  --ha-brand: #006eff;
  --ha-brand-soft: #eff6ff;
  --ha-brand-border: #bfdbfe;
  --ha-card-shadow: 0 4px 16px rgba(15, 23, 42, 0.045);
  --ha-card-hover-shadow: 0 10px 26px rgba(0, 110, 255, 0.11);
  --ha-prompt-shadow: 0 10px 28px rgba(0, 110, 255, 0.08), 0 1px 3px rgba(15, 23, 42, 0.04);
  width: min(1180px, calc(100% - 48px));
  margin: 16px auto 0;
  padding: 0 32px;
}

html.dark .home-agent {
  --ha-surface: #111827;
  --ha-surface-soft: #1e293b;
  --ha-text: #f8fafc;
  --ha-text-2: #cbd5e1;
  --ha-muted: #94a3b8;
  --ha-border: #1e293b;
  --ha-border-strong: #334155;
  --ha-brand: #38bdf8;
  --ha-brand-soft: rgba(56, 189, 248, 0.12);
  --ha-brand-border: rgba(56, 189, 248, 0.32);
  --ha-card-shadow: 0 4px 16px rgba(0, 0, 0, 0.28);
  --ha-card-hover-shadow: 0 10px 26px rgba(56, 189, 248, 0.18);
  --ha-prompt-shadow: 0 10px 28px rgba(0, 0, 0, 0.35);
}

.home-agent-prompt {
  scroll-margin-top: 88px;
}

.home-agent-prompt__bar {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 16px;
  padding: 14px 18px 14px 20px;
  border: 1.5px solid var(--ha-brand-border);
  border-radius: 14px;
  background: var(--ha-surface);
  box-shadow: var(--ha-prompt-shadow);
  transition: border-color 0.2s ease, box-shadow 0.2s ease;
}

.home-agent-prompt__bar.is-flash {
  border-color: var(--ha-brand);
  box-shadow: 0 0 0 4px rgba(0, 110, 255, 0.14);
}

.home-agent-prompt__left {
  display: flex;
  align-items: center;
  gap: 14px;
  min-width: 0;
  flex: 1;
}

.home-agent-prompt__icon {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  flex-shrink: 0;
  width: 36px;
  height: 36px;
  border: 1px solid var(--ha-brand-border);
  border-radius: 9px;
  background: var(--ha-brand-soft);
  color: var(--ha-brand);
}

.home-agent-prompt__text {
  color: var(--ha-text);
  font-size: 16px;
  font-weight: 500;
  line-height: 1.5;
  overflow-wrap: anywhere;
}

.home-agent-prompt__url {
  display: inline-block;
  margin: 0 2px;
  padding: 2px 8px;
  border: 1px solid var(--ha-brand-border);
  border-radius: 6px;
  background: var(--ha-brand-soft);
  color: var(--ha-brand);
  font-family: var(--vp-font-family-mono);
  font-size: 15px;
  font-weight: 700;
}

.home-agent-copy {
  flex-shrink: 0;
  display: inline-flex;
  align-items: center;
  gap: 6px;
  padding: 8px 16px;
  border: 1.5px solid var(--ha-brand);
  border-radius: 9px;
  background: var(--ha-brand-soft);
  color: var(--ha-brand);
  font-size: 14.5px;
  font-weight: 700;
  white-space: nowrap;
  cursor: pointer;
  transition: background 0.18s ease, color 0.18s ease;
}

.home-agent-copy:hover,
.home-agent-copy.is-copied {
  background: var(--ha-brand);
  color: #ffffff;
}

.home-agent-copy:disabled {
  cursor: not-allowed;
  opacity: 0.72;
}

.home-agent-copy:disabled:hover {
  background: var(--ha-brand-soft);
  color: var(--ha-brand);
}

.home-agent-modules {
  margin-top: 44px;
}

.home-agent-modules h2 {
  margin: 0;
  color: var(--ha-text-2);
  font-size: 16px;
  font-weight: 700;
}

.home-agent-modules > p {
  margin: 8px 0 16px;
  color: var(--ha-muted);
  font-size: 14px;
  line-height: 1.7;
}

.home-agent-grid {
  display: grid;
  grid-template-columns: repeat(6, minmax(0, 1fr));
  gap: 16px;
}

.home-agent-card {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  gap: 12px;
  min-height: 150px;
  padding: 22px 12px 20px;
  border: 1px solid var(--ha-border);
  border-radius: 14px;
  background: var(--ha-surface);
  box-shadow: var(--ha-card-shadow);
  color: var(--ha-text);
  text-align: center;
  cursor: pointer;
  transition: transform 0.2s ease, border-color 0.2s ease, box-shadow 0.2s ease;
}

.home-agent-card:hover {
  transform: translateY(-3px);
  border-color: var(--ha-brand-border);
  box-shadow: var(--ha-card-hover-shadow);
}

.home-agent-card:disabled {
  cursor: not-allowed;
  opacity: 0.72;
}

.home-agent-card:disabled:hover {
  transform: none;
  border-color: var(--ha-border);
  box-shadow: var(--ha-card-shadow);
}

.home-agent-card__icon {
  width: 28px;
  height: 28px;
  flex-shrink: 0;
  color: var(--ha-brand);
}

.home-agent-card b {
  font-size: 15.5px;
  font-weight: 600;
  line-height: 1.25;
}

.home-agent-card small {
  color: var(--ha-muted);
  font-size: 12.5px;
  line-height: 1.55;
}

.home-agent-modal {
  position: fixed;
  inset: 0;
  z-index: 100;
  display: flex;
  align-items: center;
  justify-content: center;
  padding: 20px;
  background: rgba(15, 23, 42, 0.42);
  backdrop-filter: blur(4px);
}

.home-agent-modal__card {
  display: flex;
  flex-direction: column;
  gap: 16px;
  width: 100%;
  max-width: 560px;
  padding: 24px;
  border: 1px solid var(--ha-border-strong);
  border-radius: 16px;
  background: var(--ha-surface);
  box-shadow: 0 24px 56px rgba(15, 23, 42, 0.24);
}

.home-agent-modal__head {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
}

.home-agent-modal__head h2 {
  margin: 0;
  color: var(--ha-text);
  font-size: 18px;
  font-weight: 700;
}

.home-agent-modal__close {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  width: 32px;
  height: 32px;
  border: 1px solid var(--ha-border);
  border-radius: 8px;
  background: var(--ha-surface-soft);
  color: var(--ha-muted);
  font-size: 18px;
  cursor: pointer;
}

.home-agent-modal__desc {
  margin: 0;
  color: var(--ha-text-2);
  font-size: 14.5px;
  line-height: 1.65;
}

.home-agent-modal__command {
  display: block;
  padding: 13px 15px;
  border: 1px solid var(--ha-border);
  border-radius: 10px;
  background: var(--ha-surface-soft);
  color: var(--ha-text);
  font-family: var(--vp-font-family-mono);
  font-size: 13.5px;
  line-height: 1.55;
  word-break: break-all;
  white-space: pre-wrap;
}

.home-agent-modal__actions {
  display: flex;
  justify-content: flex-end;
  gap: 10px;
}

.home-agent-modal__btn {
  padding: 8px 16px;
  border-radius: 9px;
  font-size: 14px;
  font-weight: 700;
  cursor: pointer;
}

.home-agent-modal__btn--ghost {
  border: 1.5px solid var(--ha-border-strong);
  background: var(--ha-surface);
  color: var(--ha-text);
}

.home-agent-modal__btn--primary {
  border: 1.5px solid var(--ha-brand);
  background: var(--ha-brand);
  color: #ffffff;
}

.home-agent-toast {
  position: fixed;
  left: 50%;
  bottom: 28px;
  z-index: 200;
  padding: 10px 20px;
  border-radius: 999px;
  background: #0f172a;
  color: #ffffff;
  font-size: 14px;
  font-weight: 600;
  box-shadow: 0 10px 28px rgba(15, 23, 42, 0.25);
  opacity: 0;
  pointer-events: none;
  transform: translateX(-50%) translateY(16px);
  transition: opacity 0.22s ease, transform 0.22s ease;
}

.home-agent-toast.is-show {
  opacity: 1;
  transform: translateX(-50%) translateY(0);
}

@media (max-width: 960px) {
  .home-agent-grid {
    grid-template-columns: repeat(3, minmax(0, 1fr));
  }

  .home-agent-prompt__bar {
    flex-direction: column;
    align-items: stretch;
  }

  .home-agent-copy {
    justify-content: center;
  }
}

@media (max-width: 700px) {
  .home-agent {
    width: calc(100% - 24px);
    padding: 0;
  }

  .home-agent-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }
}
</style>
