# Histogram Computation

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:57:47.220Z pushedAt=2026-12-28T11:35:01.009Z nl=2 -->

This section describes the register histogram statistics API.

## API List

| API | Function |
| --- | --- |
| [histograms](histograms.md) | • Frequency statistics:<br>$dst_i = dst_i + \sum_{j:\,src.mask_j=1}\mathbf{1}(src_j=h+i)$<br>• Cumulative statistics:<br>$dst_i = dst_i + \sum_{j:\,src.mask_j=1}\mathbf{1}(src_j\le h+i)$<br>where $h=0$ in low-bit mode and $h=128$ in high-bit mode. |

The valid range of input data is determined by `src.mask`, and the returned object inherits `dst.mask`.
