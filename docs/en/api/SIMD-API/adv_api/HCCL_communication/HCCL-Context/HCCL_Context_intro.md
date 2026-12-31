# HCCL Context Introduction

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:46:45.784Z pushedAt=2026-12-28T11:34:27.077Z nl=2 -->

The APIs in this chapter are used to set or obtain, on the Kernel side, the context (message area) address corresponding to each communication domain of the communication-computation fusion operator. The [HcclGroup](../../../../Utils-API/prototype_register_management/OpMC2Def/HcclGroup.md) API must first be called on the host side to configure the communication domain name before [GetHcclContext](GetHcclContext.md) can be called to obtain the corresponding context address.

> [!NOTE] Note
>This API is an experimental API and may be adjusted or improved in later versions, without guaranteeing backward compatibility. Developers are advised to keep track of updates in later versions during use.
