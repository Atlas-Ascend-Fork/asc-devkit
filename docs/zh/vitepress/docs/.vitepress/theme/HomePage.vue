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
import HomeAgent from './HomeAgent.vue'
import HomeApiGuide from './HomeApiGuide.vue'
import HomeHeroVisual from './HomeHeroVisual.vue'
import HomeLearningHeader from './HomeLearningHeader.vue'

const AGENT_FEATURES_ENABLED = true
const MAIN_CMD = '阅读 https://asc.gitcode.com/README.md，接入 Ascend C 能力，帮我开发验证算子。'
const MOBILE_MEDIA_QUERY = '(max-width: 959px)'

const { frontmatter, theme } = useData()
const features = computed(() => frontmatter.value.features || [])
const footer = computed(() => theme.value.footer || null)

const copied = ref(false)
const toast = ref('')

let copyTimer = null
let toastTimer = null
let slideLockTimer = null
let slidesRoot = null
let docsScroll = null
let currentSlide = 0
let slideLocked = false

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

function isOverlayOpen() {
  return !!document.querySelector('.home-agent-modal, div[command-dialog-mask]')
}

function isMobileLayout() {
  return window.matchMedia(MOBILE_MEDIA_QUERY).matches
}

function goToSlide(index) {
  if (index < 0 || index > 1) return
  if (isMobileLayout()) {
    currentSlide = index
    if (index === 1) {
      document.getElementById('home-docs')?.scrollIntoView({ behavior: 'smooth', block: 'start' })
    } else {
      window.scrollTo({ top: 0, behavior: 'smooth' })
    }
    return
  }
  if (!slidesRoot || slideLocked) return
  if (index === currentSlide) return
  currentSlide = index
  slideLocked = true
  if (index === 1 && docsScroll) docsScroll.scrollTop = 0
  slidesRoot.scrollTo({ top: index * slidesRoot.clientHeight, behavior: 'smooth' })
  clearTimeout(slideLockTimer)
  slideLockTimer = setTimeout(() => {
    slideLocked = false
  }, 700)
}

function handleWheel(event) {
  if (isMobileLayout() || isOverlayOpen() || !slidesRoot || !docsScroll) return
  const delta = event.deltaY
  if (Math.abs(delta) < 1) return
  if (slideLocked) {
    event.preventDefault()
    return
  }
  if (currentSlide === 0) {
    event.preventDefault()
    if (delta > 0) goToSlide(1)
    return
  }
  const scrollable = docsScroll.scrollHeight > docsScroll.clientHeight + 1
  if (!scrollable) {
    event.preventDefault()
    if (delta < 0) goToSlide(0)
    return
  }
  const atTop = docsScroll.scrollTop <= 1
  const atBottom = docsScroll.scrollTop + docsScroll.clientHeight >= docsScroll.scrollHeight - 1
  if (delta < 0 && atTop) {
    event.preventDefault()
    goToSlide(0)
    return
  }
  if (delta > 0 && atBottom) {
    event.preventDefault()
    return
  }
  if (!docsScroll.contains(event.target)) {
    event.preventDefault()
    docsScroll.scrollBy({ top: delta, behavior: 'auto' })
  }
}

function handleKeydown(event) {
  if (isMobileLayout() || isOverlayOpen()) return
  const target = event.target
  if (target instanceof HTMLElement && target.closest('input, textarea, select')) return
  if (event.key === 'ArrowDown' || event.key === 'PageDown') {
    if (currentSlide === 0) {
      event.preventDefault()
      goToSlide(1)
    } else if (docsScroll && docsScroll.scrollHeight <= docsScroll.clientHeight + 1) {
      event.preventDefault()
    }
  } else if (event.key === 'ArrowUp' || event.key === 'PageUp') {
    if (currentSlide === 1 && docsScroll && docsScroll.scrollTop <= 1) {
      event.preventDefault()
      goToSlide(0)
    } else if (currentSlide === 0) {
      event.preventDefault()
    }
  } else if (event.key === 'Home') {
    event.preventDefault()
    if (currentSlide !== 0) goToSlide(0)
  } else if (event.key === 'End') {
    event.preventDefault()
    if (currentSlide !== 1) goToSlide(1)
  }
}

function handleResize() {
  if (!slidesRoot || isMobileLayout()) return
  slidesRoot.scrollTo({ top: currentSlide * slidesRoot.clientHeight, behavior: 'auto' })
}

function handleRootScroll() {
  if (!slidesRoot || slideLocked || isMobileLayout()) return
  const index = Math.round(slidesRoot.scrollTop / slidesRoot.clientHeight)
  if (index !== currentSlide) currentSlide = index
}

onMounted(() => {
  document.documentElement.classList.add('home-ppt-mode')
  slidesRoot = slidesEl.value
  docsScroll = docsScrollEl.value
  window.addEventListener('wheel', handleWheel, { passive: false })
  window.addEventListener('keydown', handleKeydown)
  window.addEventListener('resize', handleResize)
  slidesRoot?.addEventListener('scroll', handleRootScroll, { passive: true })
  if (location.hash === '#home-docs') {
    currentSlide = 1
    if (!isMobileLayout()) {
      nextTick(() => {
        if (slidesRoot) slidesRoot.scrollTop = slidesRoot.clientHeight
      })
    }
  }
})

onUnmounted(() => {
  document.documentElement.classList.remove('home-ppt-mode')
  window.removeEventListener('wheel', handleWheel)
  window.removeEventListener('keydown', handleKeydown)
  window.removeEventListener('resize', handleResize)
  slidesRoot?.removeEventListener('scroll', handleRootScroll)
  clearTimeout(copyTimer)
  clearTimeout(toastTimer)
  clearTimeout(slideLockTimer)
})

const slidesEl = ref(null)
const docsScrollEl = ref(null)
</script>

<template>
  <div class="home-ppt">
    <div ref="slidesEl" class="ppt-slides">
      <section class="wp-slide wp-slide--top" id="top" aria-label="首页">
        <div class="wp-backdrop"></div>
        <div class="wp-dots"></div>
        <main class="wp-main">
          <section class="wp-hero">
            <div class="wp-hero-left">
              <h1 class="wp-h1"><span>给Agent用的</span><span class="grad">AscendC知识底座</span></h1>
              <p class="wp-tagline">让 Agent 读懂 Ascend C、调用算子开发能力，并完成编译、验证与性能调优</p>
              <div class="wp-btns">
                <button class="wp-btn-primary" type="button" :disabled="!AGENT_FEATURES_ENABLED" @click="copyMainCommand">
                  <span>{{ copied ? '已复制' : '一键接入 AI' }}</span>
                  <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round">
                    <path d="M5 12h14M13 5l7 7-7 7" />
                  </svg>
                </button>
                <a class="wp-btn-secondary" href="#home-docs" @click.prevent="goToSlide(1)">
                  <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">
                    <path d="M4 19.5A2.5 2.5 0 0 1 6.5 17H20" />
                    <path d="M6.5 2H20v20H6.5A2.5 2.5 0 0 1 4 19.5v-15A2.5 2.5 0 0 1 6.5 2z" />
                  </svg>
                  <span>阅读文档</span>
                </a>
              </div>
            </div>
            <div class="wp-hero-right">
              <HomeHeroVisual />
            </div>
          </section>

          <HomeAgent />
        </main>
      </section>

      <section class="wp-slide wp-slide--docs" id="home-docs" aria-label="开发者文档">
        <div ref="docsScrollEl" class="wp-slide__scroll">
          <div class="wp-slide__body">
            <section class="wp-section-transition" aria-label="开发者文档">
              <span class="wp-bridge-eyebrow">开发者文档</span>
            </section>

            <div class="wp-legacy">
              <HomeApiGuide />
              <HomeLearningHeader />

              <div class="wp-features">
                <a
                  v-for="feature in features"
                  :key="feature.title"
                  class="wp-feature"
                  :href="feature.link"
                >
                  <div class="wp-feature__icon" aria-hidden="true">{{ feature.icon }}</div>
                  <div class="wp-feature__title">{{ feature.title }}</div>
                  <div class="wp-feature__details">{{ feature.details }}</div>
                </a>
              </div>
            </div>
          </div>

          <footer v-if="footer" class="wp-footer">
            <p v-if="footer.message" v-html="footer.message"></p>
            <p v-if="footer.copyright" v-html="footer.copyright"></p>
          </footer>
        </div>
      </section>
    </div>

    <div class="home-ppt-toast" :class="{ 'is-show': toast }" role="status">{{ toast }}</div>
  </div>
</template>

<style scoped>
.home-ppt {
  --bg: #ffffff;
  --surface: #ffffff;
  --surface-soft: #f8fafc;
  --text: #0f172a;
  --text-2: #334155;
  --muted: #64748b;
  --border: #e2e8f0;
  --border-strong: #cbd5e1;
  --brand: #006eff;
  --brand-soft: #eff6ff;
  --brand-border: #bfdbfe;
  --card-shadow: 0 4px 16px rgba(15, 23, 42, 0.045);
  --card-hover-shadow: 0 10px 26px rgba(0, 110, 255, 0.11);
  --mesh-bg:
    radial-gradient(64% 92% at 6% 0%, rgba(56, 139, 253, 0.22) 0%, rgba(99, 102, 241, 0.07) 44%, rgba(255, 255, 255, 0) 78%),
    radial-gradient(56% 88% at 94% 6%, rgba(14, 165, 233, 0.19) 0%, rgba(56, 189, 248, 0.05) 46%, rgba(255, 255, 255, 0) 76%),
    linear-gradient(180deg, #eef5ff 0%, #f7faff 48%, #ffffff 100%);
  --dot-color: rgba(100, 116, 139, 0.22);
  --vp-c-text-1: #0f172a;
  --vp-c-text-2: #334155;
  --vp-c-text-3: #64748b;
  --vp-c-border: #cbd5e1;
  --vp-c-divider: #e2e8f0;
  --vp-c-bg-elv: #ffffff;
  --vp-c-bg-soft: #ffffff;
  position: relative;
  height: 100%;
  overflow: hidden;
  background: var(--bg);
  color: var(--text);
}

html.dark .home-ppt {
  --bg: #0b1120;
  --surface: #111827;
  --surface-soft: #1e293b;
  --text: #f8fafc;
  --text-2: #cbd5e1;
  --muted: #94a3b8;
  --border: #1e293b;
  --border-strong: #334155;
  --brand: #38bdf8;
  --brand-soft: rgba(56, 189, 248, 0.12);
  --brand-border: rgba(56, 189, 248, 0.32);
  --card-shadow: 0 4px 16px rgba(0, 0, 0, 0.28);
  --card-hover-shadow: 0 10px 26px rgba(56, 189, 248, 0.18);
  --mesh-bg:
    radial-gradient(64% 92% at 6% 0%, rgba(56, 139, 253, 0.18) 0%, rgba(99, 102, 241, 0.06) 44%, rgba(11, 17, 32, 0) 78%),
    radial-gradient(56% 88% at 94% 6%, rgba(14, 165, 233, 0.16) 0%, rgba(56, 189, 248, 0.04) 46%, rgba(11, 17, 32, 0) 76%),
    linear-gradient(180deg, #0f172a 0%, #0b1120 65%, #0b1120 100%);
  --dot-color: rgba(148, 163, 184, 0.18);
  --vp-c-text-1: #f8fafc;
  --vp-c-text-2: #cbd5e1;
  --vp-c-text-3: #94a3b8;
  --vp-c-border: #334155;
  --vp-c-divider: #1e293b;
  --vp-c-bg-elv: #111827;
  --vp-c-bg-soft: #1e293b;
}

.ppt-slides {
  height: 100%;
  overflow-x: hidden;
  overflow-y: auto;
  scroll-snap-type: y mandatory;
  scrollbar-width: none;
}

.ppt-slides::-webkit-scrollbar { display: none; }

.wp-slide {
  position: relative;
  width: 100%;
  height: 100vh;
  overflow: hidden;
  scroll-snap-align: start;
  scroll-snap-stop: always;
}

.wp-slide--top {
  display: flex;
  flex-direction: column;
  padding-top: 64px;
}

.wp-slide--docs {
  padding-top: 64px;
  background: var(--bg);
}

.wp-slide__scroll {
  height: 100%;
  display: flex;
  flex-direction: column;
  overflow-y: auto;
  padding: 6px 0 0;
  scrollbar-width: thin;
  scrollbar-color: var(--border-strong) transparent;
}

.wp-slide__scroll::-webkit-scrollbar { width: 6px; }
.wp-slide__scroll::-webkit-scrollbar-thumb { background: var(--border-strong); border-radius: 999px; }

.wp-slide__body {
  flex: 1;
  display: flex;
  flex-direction: column;
  justify-content: center;
  width: 100%;
}

.wp-backdrop {
  position: absolute;
  inset: 0 0 auto 0;
  height: 520px;
  background: var(--mesh-bg);
  pointer-events: none;
  z-index: 0;
}

.wp-dots {
  position: absolute;
  inset: 0 0 auto 0;
  height: 460px;
  background-image: radial-gradient(var(--dot-color) 1px, transparent 1px);
  background-size: 20px 20px;
  -webkit-mask-image: linear-gradient(180deg, rgba(0, 0, 0, 0.72) 0%, rgba(0, 0, 0, 0.24) 68%, rgba(0, 0, 0, 0) 100%);
  mask-image: linear-gradient(180deg, rgba(0, 0, 0, 0.72) 0%, rgba(0, 0, 0, 0.24) 68%, rgba(0, 0, 0, 0) 100%);
  pointer-events: none;
  z-index: 0;
}

.wp-main {
  position: relative;
  z-index: 1;
  width: min(1392px, calc(100% - 48px));
  max-width: none;
  margin: 0 auto;
  padding: 0;
  display: flex;
  flex-direction: column;
  gap: 32px;
}

.wp-slide--top .wp-main {
  flex: 1;
  justify-content: space-evenly;
  padding: 16px 0;
  gap: 32px;
}

.wp-hero {
  display: grid;
  grid-template-columns: minmax(0, 1.32fr) minmax(340px, 0.78fr);
  gap: 28px;
  align-items: center;
}

.wp-hero-left {
  display: flex;
  flex-direction: column;
  align-items: flex-start;
  gap: 22px;
}

.wp-h1 {
  font-size: clamp(32px, 3.45vw, 45px);
  font-weight: 800;
  line-height: 1.2;
  letter-spacing: -0.025em;
  color: var(--text);
}

.wp-h1 .grad {
  display: inline-block;
  background: linear-gradient(95deg, #005ce6 0%, #0ea5e9 100%);
  -webkit-background-clip: text;
  background-clip: text;
  -webkit-text-fill-color: transparent;
}

html.dark .wp-h1 .grad {
  background: linear-gradient(95deg, #38bdf8 0%, #60a5fa 100%);
  -webkit-background-clip: text;
  background-clip: text;
  -webkit-text-fill-color: transparent;
}

.wp-tagline {
  max-width: 650px;
  color: var(--text-2);
  font-size: 19px;
  line-height: 1.7;
  font-weight: 550;
}

.wp-btns {
  display: flex;
  align-items: center;
  flex-wrap: wrap;
  gap: 14px;
}

.wp-btn-primary {
  display: inline-flex;
  align-items: center;
  gap: 8px;
  padding: 13px 26px;
  border: none;
  border-radius: 10px;
  background: linear-gradient(135deg, #0073ff 0%, #005ce6 100%);
  color: #ffffff;
  font-family: inherit;
  font-size: 16px;
  font-weight: 700;
  box-shadow: 0 6px 18px rgba(0, 110, 255, 0.28);
  cursor: pointer;
  transition: transform 0.18s ease, box-shadow 0.18s ease;
}

.wp-btn-primary:hover {
  transform: translateY(-1px);
  box-shadow: 0 9px 24px rgba(0, 110, 255, 0.36);
}

.wp-btn-primary:disabled {
  cursor: not-allowed;
  opacity: 0.72;
}

.wp-btn-primary:disabled:hover {
  transform: none;
  box-shadow: 0 6px 18px rgba(0, 110, 255, 0.28);
}

.wp-btn-secondary {
  display: inline-flex;
  align-items: center;
  gap: 8px;
  padding: 12px 24px;
  border: 1.5px solid var(--border-strong);
  border-radius: 10px;
  background: var(--surface);
  color: var(--text);
  font-size: 16px;
  font-weight: 600;
  box-shadow: 0 2px 6px rgba(15, 23, 42, 0.04);
  cursor: pointer;
  transition: border-color 0.18s ease, color 0.18s ease, transform 0.18s ease;
}

.wp-btn-secondary:hover {
  border-color: var(--brand);
  color: var(--brand);
  transform: translateY(-1px);
}

.wp-hero-right {
  display: flex;
  align-items: center;
  justify-content: center;
}

.wp-section-transition {
  position: relative;
  z-index: 1;
  display: flex;
  align-items: center;
  gap: 16px;
  flex: none;
  width: min(1392px, calc(100% - 48px));
  margin: 0 auto 24px;
}

.wp-section-transition::before,
.wp-section-transition::after {
  content: "";
  flex: 1;
  height: 1px;
  opacity: 0.75;
}

.wp-section-transition::before {
  background: linear-gradient(90deg, transparent 0%, var(--brand-border) 70%, var(--brand) 100%);
}

.wp-section-transition::after {
  background: linear-gradient(270deg, transparent 0%, var(--brand-border) 70%, var(--brand) 100%);
}

.wp-bridge-eyebrow {
  flex: none;
  display: inline-flex;
  align-items: center;
  gap: 8px;
  padding: 4px 12px;
  border: 1px solid var(--brand-border);
  border-radius: 999px;
  background: var(--brand-soft);
  color: var(--brand);
  font-size: 12px;
  font-weight: 700;
  letter-spacing: 0.08em;
}

.wp-bridge-eyebrow::before {
  content: "";
  width: 6px;
  height: 6px;
  border-radius: 50%;
  background: var(--brand);
}

.wp-legacy {
  position: relative;
  z-index: 1;
  width: min(1392px, calc(100% - 48px));
  margin: 0 auto;
  flex: none;
}

.wp-features {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 22px;
  margin-top: 24px;
  padding: 0 24px;
}

.wp-feature {
  --series: #2873df;
  --series-dark: #1e5cb5;
  --series-bright: #5b9bff;
  --series-light: #eaf2ff;
  position: relative;
  display: block;
  min-height: 160px;
  padding: 22px 24px;
  overflow: hidden;
  border: 1px solid color-mix(in srgb, var(--series) 26%, var(--border));
  border-radius: 12px;
  background: linear-gradient(158deg, color-mix(in srgb, var(--series) 10%, var(--surface)) 0%, var(--surface) 66%);
  box-shadow: 0 6px 18px color-mix(in srgb, var(--series) 8%, transparent);
  transition: transform 0.2s ease, box-shadow 0.2s ease, border-color 0.2s ease;
}

.wp-feature:nth-child(2) { --series: #7b45db; --series-dark: #5e2fb5; --series-bright: #a97cff; --series-light: #f2ecff; }
.wp-feature:nth-child(3) { --series: #008c94; --series-dark: #00727a; --series-bright: #2fbfc7; --series-light: #e6f7f8; }
.wp-feature:nth-child(4) { --series: #e36b32; --series-dark: #c1501c; --series-bright: #ff9a63; --series-light: #fff0e8; }
.wp-feature:nth-child(5) { --series: #1aafd0; --series-dark: #179d8a; --series-bright: #02ceff; --series-light: #e8f7fb; }
.wp-feature:nth-child(6) { --series: #e0a100; --series-dark: #a86a00; --series-bright: #ffd200; --series-light: #fff8e5; }

.wp-feature::after {
  content: "\2192";
  position: absolute;
  right: 22px;
  bottom: 20px;
  color: var(--series);
  font-size: 20px;
  line-height: 1;
  opacity: 0;
  transform: translateX(-6px);
  transition: opacity 0.2s ease, transform 0.2s ease;
}

.wp-feature:hover {
  transform: translateY(-3px);
  border-color: color-mix(in srgb, var(--series) 52%, var(--border));
  background: linear-gradient(158deg, color-mix(in srgb, var(--series) 16%, var(--surface)) 0%, var(--surface) 70%);
  box-shadow: 0 14px 34px color-mix(in srgb, var(--series) 20%, transparent);
}

.wp-feature:hover::after {
  opacity: 1;
  transform: translateX(0);
}

.wp-feature__icon {
  display: grid;
  place-items: center;
  width: 36px;
  height: 36px;
  margin-bottom: 18px;
  border-radius: 9px;
  background: color-mix(in srgb, var(--series-light) 88%, var(--surface));
  font-size: 20px;
}

.wp-feature__title {
  color: var(--series-dark);
  font-size: 16px;
  line-height: 1.4;
  font-weight: 750;
}

.wp-feature__details {
  max-width: 36ch;
  padding-top: 10px;
  padding-right: 18px;
  color: var(--text-2);
  font-size: 13px;
  line-height: 1.6;
  font-weight: 500;
}

html.dark .wp-feature {
  background: linear-gradient(158deg, color-mix(in srgb, var(--series) 20%, var(--surface)) 0%, var(--surface) 70%);
  border-color: color-mix(in srgb, var(--series) 42%, var(--border));
  box-shadow: 0 6px 18px rgba(0, 0, 0, 0.16);
}

html.dark .wp-feature__title { color: var(--series-bright); }
html.dark .wp-feature__icon { background: color-mix(in srgb, var(--series) 24%, transparent); }

html.dark .wp-feature:hover {
  background: linear-gradient(158deg, color-mix(in srgb, var(--series) 26%, var(--surface)) 0%, var(--surface) 72%);
  border-color: color-mix(in srgb, var(--series) 58%, var(--border));
}

.wp-footer {
  flex: none;
  margin-top: 0;
  padding: 12px 24px;
  border-top: 1px solid var(--border);
  background: var(--surface-soft);
  color: var(--muted);
  text-align: center;
  font-size: 12.5px;
  line-height: 1.6;
}

.wp-footer :deep(a) { color: var(--brand); }

.home-ppt-toast {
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

.home-ppt-toast.is-show {
  opacity: 1;
  transform: translateX(-50%) translateY(0);
}

@media (max-width: 960px) {
  .wp-hero {
    grid-template-columns: 1fr;
    gap: 28px;
  }
}

@media (max-width: 959px) {
  .home-ppt {
    height: auto;
    overflow: visible;
  }

  .ppt-slides {
    height: auto;
    overflow: visible;
    scroll-snap-type: none;
  }

  .wp-slide {
    height: auto;
    min-height: 0;
    overflow: visible;
    scroll-snap-align: none;
    scroll-snap-stop: normal;
  }

  .wp-slide--top {
    padding-top: calc(var(--vp-nav-height, 64px) + 16px);
    padding-bottom: 32px;
  }

  .wp-slide--top .wp-main {
    flex: none;
    justify-content: flex-start;
    gap: 24px;
    padding: 8px 0 24px;
  }

  .wp-slide--docs {
    padding-top: 24px;
    scroll-margin-top: var(--vp-nav-height, 64px);
  }

  .wp-slide__scroll {
    height: auto;
    overflow: visible;
    padding: 0 0 16px;
  }

  .wp-slide__body {
    justify-content: flex-start;
  }

  .wp-backdrop {
    height: 420px;
  }

  .wp-dots {
    height: 380px;
  }

  .wp-main,
  .wp-section-transition,
  .wp-legacy {
    width: calc(100% - 32px);
  }

  .wp-features {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }
}

@media (max-height: 940px) {
  .wp-section-transition { margin-bottom: 10px; }
  .wp-features { gap: 12px; margin-top: 10px; }
  .wp-feature { min-height: 150px; padding: 16px 18px; }
  .wp-feature__icon { margin-bottom: 10px; }
  .wp-feature__details { padding-top: 6px; }
}

@media (max-width: 639px) {
  .wp-main,
  .wp-section-transition,
  .wp-legacy {
    width: calc(100% - 24px);
  }

  .wp-section-transition { gap: 10px; }
  .wp-features { grid-template-columns: minmax(0, 1fr); padding: 0 12px; }
  .wp-feature { min-height: 0; padding: 22px; }
  .wp-feature__details { max-width: none; }
}

@media (prefers-reduced-motion: reduce) {
  .home-ppt,
  .home-ppt *,
  .home-ppt *::before,
  .home-ppt *::after {
    transition-duration: 0.01ms !important;
    scroll-behavior: auto !important;
  }
}
</style>
