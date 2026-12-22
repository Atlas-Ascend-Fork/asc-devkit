<!--
  Copyright (c) 2026 Huawei Technologies Co., Ltd.
  This program is free software, you can redistribute it and/or modify it under the terms and conditions of
  CANN Open Software License Agreement Version 2.0 (the "License").
  Please refer to the License for details. You may not use this file except in compliance with the License.
  THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
  INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
  See LICENSE in the root of the software repository for the full text of the License.
-->

<template>
  <div class="home-hero-visual">
    <svg
      class="wp-topo-svg"
      viewBox="0 0 380 184"
      fill="none"
      xmlns="http://www.w3.org/2000/svg"
      role="img"
      aria-label="AI 到 asc-harness 及原子化能力模块连接拓扑"
    >
      <defs>
        <radialGradient id="wpHubGlow" cx="50%" cy="50%" r="50%">
          <stop offset="0%" stop-color="#38BDF8" stop-opacity="0.52" />
          <stop offset="55%" stop-color="#006EFF" stop-opacity="0.18" />
          <stop offset="100%" stop-color="#006EFF" stop-opacity="0" />
        </radialGradient>
        <linearGradient id="wpHubFill" x1="0" y1="0" x2="1" y2="1">
          <stop offset="0%" stop-color="#06B6D4" />
          <stop offset="100%" stop-color="#006EFF" />
        </linearGradient>
        <filter id="wpDotGlow" x="-80%" y="-80%" width="260%" height="260%">
          <feGaussianBlur stdDeviation="2.2" result="blur" />
          <feMerge>
            <feMergeNode in="blur" />
            <feMergeNode in="SourceGraphic" />
          </feMerge>
        </filter>
        <filter id="wpHubShadow" x="-25%" y="-25%" width="150%" height="150%">
          <feDropShadow dx="0" dy="4" stdDeviation="5" flood-color="#006EFF" flood-opacity="0.22" />
        </filter>
      </defs>

      <path d="M78,84 L162,84" stroke="var(--topo-base)" stroke-width="2" fill="none" />
      <path d="M216,84 C264,84 278,18 320,18" stroke="var(--topo-base)" stroke-width="1.8" fill="none" />
      <path d="M216,84 C268,84 282,51 320,51" stroke="var(--topo-base)" stroke-width="1.8" fill="none" />
      <path d="M216,84 L320,84" stroke="var(--topo-base)" stroke-width="1.8" fill="none" />
      <path d="M216,84 C268,84 282,117 320,117" stroke="var(--topo-base)" stroke-width="1.8" fill="none" />
      <path d="M216,84 C264,84 278,150 320,150" stroke="var(--topo-base)" stroke-width="1.8" fill="none" />

      <path class="wp-flow-line" d="M78,84 L162,84" stroke="var(--topo-primary)" stroke-width="2" fill="none" />
      <path class="wp-flow-line" d="M216,84 C264,84 278,18 320,18" stroke="var(--topo-stroke)" stroke-width="1.8" fill="none" />
      <path class="wp-flow-line" d="M216,84 C268,84 282,51 320,51" stroke="var(--topo-stroke)" stroke-width="1.8" fill="none" />
      <path class="wp-flow-line" d="M216,84 L320,84" stroke="var(--topo-stroke)" stroke-width="1.8" fill="none" />
      <path class="wp-flow-line" d="M216,84 C268,84 282,117 320,117" stroke="var(--topo-stroke)" stroke-width="1.8" fill="none" />
      <path class="wp-flow-line" d="M216,84 C264,84 278,150 320,150" stroke="var(--topo-stroke)" stroke-width="1.8" fill="none" />

      <circle r="4" fill="#006EFF" filter="url(#wpDotGlow)">
        <animateMotion dur="1.7s" begin="-0.7s" repeatCount="indefinite" path="M78,84 L162,84" />
      </circle>
      <circle r="3.4" fill="#0EA5E9" filter="url(#wpDotGlow)">
        <animateMotion dur="2.1s" begin="-0.3s" repeatCount="indefinite" path="M216,84 C264,84 278,18 320,18" />
      </circle>
      <circle r="3.4" fill="#006EFF" filter="url(#wpDotGlow)">
        <animateMotion dur="2.1s" begin="-0.75s" repeatCount="indefinite" path="M216,84 C268,84 282,51 320,51" />
      </circle>
      <circle r="3.4" fill="#0EA5E9" filter="url(#wpDotGlow)">
        <animateMotion dur="2.1s" begin="-1.15s" repeatCount="indefinite" path="M216,84 L320,84" />
      </circle>
      <circle r="3.4" fill="#006EFF" filter="url(#wpDotGlow)">
        <animateMotion dur="2.1s" begin="-1.55s" repeatCount="indefinite" path="M216,84 C268,84 282,117 320,117" />
      </circle>
      <circle r="3.4" fill="#0EA5E9" filter="url(#wpDotGlow)">
        <animateMotion dur="2.1s" begin="-1.9s" repeatCount="indefinite" path="M216,84 C264,84 278,150 320,150" />
      </circle>

      <circle cx="46" cy="84" r="32" fill="var(--node-bg)" stroke="var(--topo-stroke)" stroke-width="1.8" />
      <line x1="39" y1="77" x2="53" y2="77" stroke="var(--topo-primary)" stroke-width="1.8" />
      <line x1="39" y1="77" x2="46" y2="92" stroke="var(--topo-primary)" stroke-width="1.8" />
      <line x1="53" y1="77" x2="46" y2="92" stroke="var(--topo-primary)" stroke-width="1.8" />
      <circle cx="39" cy="77" r="3" fill="var(--topo-primary)" />
      <circle cx="53" cy="77" r="3" fill="var(--topo-primary)" />
      <circle cx="46" cy="92" r="3" fill="#0EA5E9" />
      <text x="46" y="135" text-anchor="middle" font-size="13" font-weight="800" fill="var(--muted)" letter-spacing="1.2">AI</text>

      <circle class="wp-hub-halo" cx="189" cy="84" r="48" fill="url(#wpHubGlow)" />
      <circle cx="189" cy="84" r="28" fill="var(--node-bg)" stroke="var(--topo-stroke)" stroke-width="1.8" filter="url(#wpHubShadow)" />
      <rect x="174" y="69" width="30" height="30" rx="8" fill="url(#wpHubFill)" />
      <path d="M189 76.2L195.8 90.8H192.6L191.1 87.4H186.9L185.4 90.8H182.2L189 76.2ZM190.1 84.9L189 82.2L187.9 84.9H190.1Z" fill="#FFFFFF" />
      <text x="189" y="135" text-anchor="middle" font-size="13" font-weight="800" fill="var(--brand)" font-family="Cascadia Code, SF Mono, Consolas, monospace">asc-harness</text>

      <circle class="wp-target-ring" cx="336" cy="18" r="14.5" fill="var(--node-bg)" style="animation-delay:0s" />
      <path d="M331 14.5h10v6.2h-5.2l-2.2 2v-2h-2.6z" stroke="var(--topo-primary)" stroke-width="1.5" fill="none" stroke-linejoin="round" />
      <circle class="wp-target-ring" cx="336" cy="51" r="14.5" fill="var(--node-bg)" style="animation-delay:0.4s" />
      <path d="M337 44.8L332.2 51.5h3.8l-.6 5.4 5.2-6.8h-4z" stroke="var(--topo-primary)" stroke-width="1.5" fill="none" stroke-linejoin="round" />
      <circle class="wp-target-ring" cx="336" cy="84" r="14.5" fill="var(--node-bg)" style="animation-delay:0.8s" />
      <ellipse cx="336" cy="80.2" rx="5.2" ry="2.1" stroke="var(--topo-primary)" stroke-width="1.5" fill="none" />
      <path d="M330.8 80.2v7.6c0 1.2 2.3 2.1 5.2 2.1s5.2-.9 5.2-2.1v-7.6" stroke="var(--topo-primary)" stroke-width="1.5" fill="none" />
      <circle class="wp-target-ring" cx="336" cy="117" r="14.5" fill="var(--node-bg)" style="animation-delay:1.2s" />
      <path d="M333 113.8L330.2 117l2.8 3.2M339 113.8L341.8 117l-2.8 3.2" stroke="var(--topo-primary)" stroke-width="1.6" fill="none" stroke-linecap="round" stroke-linejoin="round" />
      <circle class="wp-target-ring" cx="336" cy="150" r="14.5" fill="var(--node-bg)" style="animation-delay:1.6s" />
      <path d="M336 144l5 2v3.6c0 3-2.1 5.1-5 6-2.9-.9-5-3-5-6v-3.6z" stroke="var(--topo-primary)" stroke-width="1.5" fill="none" stroke-linejoin="round" />
      <text x="336" y="177" text-anchor="middle" font-size="11.5" font-weight="800" fill="var(--muted)" letter-spacing="1.1">ATOMIC</text>
    </svg>
  </div>
</template>

<style scoped>
.home-hero-visual {
  --topo-base: #bfdbfe;
  --topo-stroke: #3b82f6;
  --topo-primary: #006eff;
  --node-bg: #ffffff;
  --brand: #006eff;
  --muted: #64748b;
  display: flex;
  align-items: center;
  justify-content: center;
  width: 100%;
}

html.dark .home-hero-visual {
  --topo-base: rgba(56, 189, 248, 0.26);
  --topo-stroke: #38bdf8;
  --topo-primary: #38bdf8;
  --node-bg: rgba(15, 23, 42, 0.94);
  --brand: #38bdf8;
  --muted: #94a3b8;
}

.wp-topo-svg {
  display: block;
  width: 100%;
  max-width: 420px;
  height: auto;
  overflow: visible;
  margin: 0 auto;
}

@keyframes wpDashFlow {
  from {
    stroke-dashoffset: 24;
  }
  to {
    stroke-dashoffset: 0;
  }
}

@keyframes wpHubBreath {
  0%,
  100% {
    transform: scale(1);
    opacity: 0.72;
  }
  50% {
    transform: scale(1.14);
    opacity: 1;
  }
}

@keyframes wpNodeGlow {
  0%,
  100% {
    stroke: #60a5fa;
    stroke-width: 1.5;
  }
  50% {
    stroke: #006eff;
    stroke-width: 2.3;
  }
}

.wp-flow-line {
  stroke-dasharray: 5 7;
  animation: wpDashFlow 1.35s linear infinite;
}

.wp-hub-halo {
  transform-box: fill-box;
  transform-origin: center;
  animation: wpHubBreath 2.8s ease-in-out infinite;
}

.wp-target-ring {
  animation: wpNodeGlow 2.4s ease-in-out infinite;
}

@media (prefers-reduced-motion: reduce) {
  .wp-topo-svg * {
    animation: none !important;
  }
}
</style>
