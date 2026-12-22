# ImmortalWrt - MT798x

```
This repository is worked on ImmortalWrt with MTK OpenWrt Feeds patches imported.
```

## Commit Cutoff Revisions

### ImmortalWrt: [8801380](https://github.com/immortalwrt/immortalwrt/commit/8801380bef723c416a802c27d1d7fd09a87167bf)

```
odhcp6c: refresh bindings after on-link prefix changes
```

Merged as a fast-forward of the `Merge Official Source` stream through `aff0c070a11` (`Merge Official Source`) plus `8801380bef7`. The previous cutoff was `718b8893212` (merged as `7377ae9621d`). Notable changes in this batch: OpenSSL 3.5.10 (13 CVEs), dropbear 2026.95, dnsmasq upstream CVE fixes, busybox udhcpc/nslookup/tar/awk fixes, uhttpd keygen hardening, and MTK mt7530/PPE backports. The OpenSSL merge conflict was resolved by keeping the local KTLS/`--as-needed`/`CC="gcc"` customizations on the new 3.5.10 base; the duplicated upstream `722-01/02` mt7530 backports were dropped in favour of the locally rebased `743-03/04` (same upstream commits), so the full 6.12.121 ordered replay stays at 0 rejects / 0 failed hunks.

### MTK OpenWrt Feeds: [fed7034](https://github.com/mediatek/mtk-openwrt-feeds/commit/fed7034f0330ac62f9777396f0dd14e4bbca7ce8)

```
[kernel-6.12][common][mmc][Add emmc support for mt7986]
```

The current tree is based on chasey `25.12` @ `419ca3e139f3052a243fed30ae2795552910ac59` for MTK-side follow-up work, but its feed commits are based on kernel 6.12.118. Only the portable subset that applies cleanly to the local 6.12.121 tree has been imported; complex HNAT/QDMA/WED feed semantics are still pending a 6.12.121 rebase. See `driver-reuse-assessment.md` for the current porting status.

### Kernel: [6.12.123](https://cdn.kernel.org/pub/linux/kernel/v6.x/ChangeLog-6.12.123)

```
Linux 6.12.123 (stable, 2026-12-19; tarball sha256 392e4f76ff9c70efabf4dc6d35ed340934b8b8
c58e1c02fe8e19c53d842d37d5)
```

Bumped from 6.12.122. The release carries 750 stable commits. The one directly relevant local change is upstream `f7e37c50833e` / `62a62abea3150` ("net: ethernet: mtk_eth_soc: reset dma_addr for every RX"): `mtk_poll_rx()` had kept one `dma_addr_t` across the whole poll loop and only refreshed it when a replacement buffer was mapped, so release paths re-armed a descriptor with mixed high/low address bits. With `MTK_36BIT_DMA` and DRAM above 4 GiB (reported on an MT7988 board with 8 GiB) the hardware DMAed into memory it did not own, silently corrupting page-cache/page-table pages and panicking during SER. The upstream fix moves `dma_addr = DMA_MAPPING_ERROR` to the top of every loop iteration.

Three local MediaTek patches touched the same `mtk_poll_rx()` hunk and were rebased to keep the upstream per-iteration reset intact: `999-eth-09` (RSS), `999-eth-46` (tunnel offload) and `999-zzz-5110` (rx-ppd redirect). Each now carries the upstream comment block + reset as context between `int mac = 0;` and the descriptor load; `999-eth-09` also drops the redundant function-scope `= DMA_MAPPING_ERROR` initializer.

Also ported this batch: `999-eth-58` — RX_CERCNT error accounting fix from Yuzhii `60a0b3a2c2f`: `rx_errors` was set from `rx_checksum_errors` (RX_CERCNT, an L3/L4 checksum counter that the IP stack already accounts as `InHdrErrors`), producing phantom MAC-level receive errors in `ip -s link` / `/proc/net/dev`. It now aggregates the real MAC counters (`rx_fcs_errors` + `rx_short_errors` + `rx_long_errors` + `rx_overflow`), with the old mapping preserved for MT7628 which has no separate counters; RX_CERCNT stays visible via `ethtool -S` as `rx_checksum_errors`.

Verification: **`patch -f -p1` full ordered replay on a fresh 6.12.123 tree: 1073/1073 patches applied, 0 rejects, 0 failed hunks**; source-level checks confirm both the upstream per-iteration `dma_addr` reset and the new `rx_errors` aggregation survive in the final `mtk_eth_soc.c`. `git diff --check` clean. **Full `make -j6 world` build on the 6.12.123 tree: `BUILD_EXIT=0`** (2026-12-21, log `.buildlogs/full-6.12.123-20261221-112942.log`, 0 fatal lines, 70 sysupgrade images, 134 `6.12.123` apks incl. `kmod-mt_wifi-6.12.123.7.6.7.3-r1.apk` / `kmod-warp` / `kmod-conninfra` / `kmod-mediatek_hnat`, rootfs `lib/modules/6.12.123/` has `mt_wifi.ko` / `mtk_warp*.ko` / `conninfra.ko`). No stale `6.12.122` apks in `bin/`. Real-hardware validation is still **not** claimed.

Upstream research (2026-12-21, via `gh-proxy.org`): ImmortalWrt `openwrt-25.12` (`8801380bef`), chasey `25.12` (`6b6cb49719c`), padavanonly `openwrt-24.10-6.6` (`c377f2a9263`), DOITfit `mtwifi-7.6.7.3` (`1052e6470b`) and MTK feeds `main` (`dc15e8aadea`) are all unchanged since the last research. Yuzhii `openwrt-24.10-6.6` advanced `3806e1b888d` → `7eeb5d777f` with 4 commits; 3 are 6.6-only housekeeping (kernel 6.6.166 bump/refresh, `xor-neon-arm64.ko` rename — not applicable to 6.12), and the RX_CERCNT fix was ported as `999-eth-58`.

### 6.12.123 follow-up fixes (2026-12-22)

The earlier XOR assessment was corrected after comparing the actual 6.12.122 and 6.12.123 archives: 6.12.123 also contains upstream `d0afe9a25e94`, which builds `arch/arm64/lib/xor-neon-arm64.ko` instead of `xor-neon.ko`. Yuzhii `7eeb5d777f` is therefore applicable to this tree. `KernelPackage/lib-xor` now matches `xor-neon*.ko` and derives the AutoProbe name from the module actually built, rather than silently omitting the arm64 provider.

MTK feed `a8e808abc335` was applied to the vendored AN8855 switch application: `AIR_MALLOC` takes `size_t`, matching libc `malloc()` on both 32-bit and 64-bit targets; `switch` is release 2. The feed's NPU/firmware and MAC80211 updates were not imported into this mt_wifi-based tree without a selected consumer and runtime validation.

padavanonly `711843c0f6e` was reviewed against a fully patched 7.6.7.3 source tree instead of being copied wholesale. Three missing guards were added as `065`–`067`: reject all-zero personal PMKs before AP PTK derivation, enforce PortSecured on the non-header-translated AP RX path, and reject a non-zero FT KDP event length with a NULL payload. The other RNG/OWE/EAPOL/SAE/WPS/PMF/IAPP/WNM/GAS/RRM/fragment topics are already covered by the chasey-derived series; duplicate FT bounds and SAE/RSN cleanup changes were deliberately not stacked again.

Verification (2026-12-22): `vmlinux` + `modules` on a clean 6.12.123 source tree with `CONFIG_MD_RAID456=m` produced `crypto/xor.ko` (`depends=xor-neon-arm64`) and `arch/arm64/lib/xor-neon-arm64.ko` (`vermagic=6.12.123 SMP mod_unload aarch64`), and `KernelPackage/lib-xor` resolves `FILES` and `AUTOLOAD` to these exact names. `make package/mtk/applications/switch/{clean,compile}` produced `switch-2.apk` with 0 warnings; a `-m32` type check rejects the old `long unsigned int` prototype and accepts `size_t`. `make package/mtk/drivers/mt_wifi/{clean,compile}` applied all 70 `patches-7673` with 0 failed hunks, 0 `.rej`, 0 fuzz, and produced `kmod-mt_wifi-6.12.123.7.6.7.3-r1.apk` containing `mt_wifi.ko`; the three guards and their `.o` files were confirmed in the real build directory. Real-hardware validation is still **not** claimed.

### MTK feed follow-up ports (2026-12-23)

MTK feeds `main` advanced `dc15e8aadea` → `73cec6695fab` with 6 commits. Two directly affect patches in this tree:

- `73cec669` refreshes `999-sfp-03` to v2 ("Fix log-dump logic and remove line-side interface status dump"). Ported onto the 6.12.123 ordered patch stream: the `phylink_resolve()` debug hunk now emits only the system-side link status when the link is down, anchored to the actual `else { phylink_mac_pcs_get_state(...) }` branch produced by the preceding phylink patches (the feed's raw v2 hunk line numbers were based on a different phylink layout).
- `fb635623` refreshes `999-eth-09` to v7 (adding v6 "Fix concurrent access to RX statistics and DIM state" and v7 "Fix RSS configuration update sequence"), ported onto our 6.12.122/123-rebased `999-eth-09` plus its companion `999-eth-33`:
  - `rx_events` / `rx_packets` / `rx_bytes` in `struct mtk_eth` (added by `999-eth-33`) become `atomic_t`; `mtk_poll_rx()` uses `atomic_add()` on completion and `mtk_handle_irq_rx()` uses `atomic_inc()`, and `dim_update_sample()` reads them with `atomic_read()` under `eth->dim_lock` (v6).
  - new `mtk_rss_pause()` (with `read_poll_timeout()` on `MTK_RSS_CFG_RDY` / `MTK_RSS_CFG_TIMEOUT_US` and a timeout warning) and `mtk_rss_resume()` helpers replace the open-coded `MTK_RSS_CFG_REQ` toggles. `mtk_rss_init()`, `mtk_rss_uninit()` (disables RSS even on pause timeout) and `mtk_set_rxfh()` (early return when no key/indir, error propagation on pause timeout) now pause hardware before programming/clearing RSS state and resume afterwards (v7).

The other four feed commits (`23cf5a09`, `b80ec7b2` autobuild MAC80211 patch fixes; `f195e6c7` NPU driver/firmware; `a8e808ab` AN8855 32-bit `AIR_MALLOC` fix, already applied separately in `8a321eaad8b`) have no applicable target in this mt_wifi-based tree without a selected NPU consumer. All other tracked upstreams (ImmortalWrt `openwrt-25.12`, chasey `25.12`, padavanonly, Yuzhii, DOITfit `mtwifi-7.6.7.3`) were unchanged.

Verification: clean-tree `patch -f -p1` ordered replay **1073/1073, 0 rejects, 0 failed hunks**; `phylink.o` and `mtk_eth_soc.o` compile cleanly. Full `make -j6 world` on 6.12.123: **`BUILD_EXIT=0`** (2026-12-23, log `.buildlogs/full-6.12.123-mtkfeeds-20261223-000733.log`, 0 fatal lines, 70 sysupgrade images, 93 initramfs images, 134 `6.12.123` apks, `mt_wifi.ko` / `mtk_warp*.ko` / `conninfra.ko` present in rootfs). Real-hardware validation is still **not** claimed.

### Kernel: [6.12.122](https://cdn.kernel.org/pub/linux/kernel/v6.x/ChangeLog-6.12.122)

```
Linux 6.12.122 (stable, 2026-12-14; tarball sha256 9996dbb27157f37e
ad16b49d64fef540a5a49e87165aeb129dd088d1dfc18f3a)
```

Bumped from 6.12.121 (sha256 `7b2d2012e6ec4014dd...`). The 6.12.122 release carries 590 stable patches; no MediaTek ethernet/PPE/DTS changes, but two areas of the local patch series needed rebasing:

- **netfilter conntrack** (`041f42b4fad1`, stable backport of `9efdefb098e5` "conntrack: prevent helper extension relocation") introduces `NF_CT_EXT_TYPE_SIZE()`. The MTK feed rebase `c3fa477d4f4` for `999-ppe-38` was applied verbatim (`sizeof(...)` → `NF_CT_EXT_TYPE_SIZE(...)`, hunk offset 70→72); the local file is now byte-identical to the feed's post-change version.
- **b53 DSA ARL** — 6.12.122 picked up stable `7044d69c9018` (upstream `a6e4fd38`, identical to local backport `612-01`) plus `aeec68306741` ("clear stale state when creating an ARL entry"). Dropped the now-upstreamed `612-01` and folded its unique `b53_arl_read_25` conversion into `611-04`; `612-02` and `612-03` were adjusted to the new `b53_arl_read(dev, const u8 *mac, ...)` signature and the upstream removal of `fwd_entry = 0`. `612-07`/`613-06` apply unchanged once the earlier hunks are fixed. Functional equivalence was checked by replaying against a reconstructed pre-stable base: final `b53_common.c` differs from the old result only by the two upstream clear-stale lines.

Also carried in this batch (kept from in-progress work): the `719` `pskb_expand_head()` backport (replaces `BUG_ON()` on caller errors with `-EINVAL` + `DEBUG_NET_WARN_ON_ONCE`, still not upstream through 6.12.122) and the `999-eth-17` NAPI weight v2 rebase (register at `NAPI_POLL_WEIGHT` before raising to 256, avoiding the core's >64 weight warning).

Verification: **`patch -f -p1` full ordered replay on a fresh 6.12.122 tree: 1072/1072 patches applied, 0 rejects, 0 failed hunks** (one patch dropped as upstreamed by 6.12.122, two more dropped by the parallel mt7530 cleanup). `git diff --check` clean. **Full `make -j6 world` build on the 6.12.122 tree: `BUILD_EXIT=0`** (2026-12-18, log `.buildlogs/full-6.12.122-20261218-135453.log`, 0 fatal lines, 70 sysupgrade images, 134 `6.12.122` apks including `kmod-mt_wifi-6.12.122.7.6.7.3-r1.apk` / `kmod-warp` / `kmod-conninfra` / `kmod-mediatek_hnat`). Real-hardware validation is still **not** claimed. The earlier 6.12.121 full build baseline (`.buildlogs/full-6.12.121-20261214-071245.log`) remains historical.

Upstream research (2026-12-17): ImmortalWrt `openwrt-25.12` still `8801380bef`; Yuzhii `b69a0a`/`3806e1b888`, DOITfit `1052e6470b` unchanged. chasey `25.12` advanced `419ca3e139f` → `6b6cb49719c` with one commit (`dropbear: backport CVE-2026-146431 ECDSA timing fixes`) — **not ported**: the local tree already ships dropbear 2026.95, whose source contains all three fixes (`m_mp_burn`, modulus-sized `digidx`, ECDSA nonce randomisation), verified against the upstream tarball. MTK feeds `main` advanced `dd831021a6f` → `dc15e8aadea` (3 commits): the mt7530 backport removals were already covered locally (`4036b11d089`), and the ppe-38 rebase was included in the 6.12.122 bump. The remaining feed commit `dc15e8aadea` refreshes three 6.12 patches and is **now ported**: `999-ppe-11` v2 (`div64_u64()` for 64-bit byte/packet averages), `999-ppe-29` v2 (`#ifdef CONFIG_XFRM` guard around `dst_xfrm()`, fixing builds with XFRM disabled), and the functional parts of `999-eth-90` v18 (`unsigned long long` casts for `%llx` printf args and `#ifdef CONFIG_PCS_MTK_USXGMII` guards around the USXGMII debugfs entry). The local eth-90 keeps its v16 `qdma_queue[MTK_QDMA_NUM_QUEUES]` variant (does not take the feed v17 `qdma_queue[128]` change); only the v18 build fixes were merged in. Verified by a clean-tree ordered replay (1072/1072, 0 rejects) and source-level checks in the replayed tree; full build result is tracked separately.

Upstream research (2026-12-18): re-checked all upstreams through `gh-proxy.org`. ImmortalWrt `openwrt-25.12`, chasey `25.12`, Yuzhii, DOITfit `mtwifi-7.6.7.3` and MTK feeds `git01` show no new relevant changes. padavanonly `openwrt-24.10-6.6` advanced `c7b9308b29a` → `c377f2a9263` with two commits: `711843c0f6e` (18 new `mt_wifi` security patches) and `c377f2a9263` (large 6.6-specific HNAT/ethernet fix set). **Not ported in this batch**: both target mt_wifi 7.6.6.1 / kernel 6.6 (local tree is 7.6.7.3 / 6.12). Most of the 18 security topics are already covered by the local chasey-derived `042`–`064` series (verified by patch-content comparison); two remaining candidates (`029` empty-PMK-slot check, `032` AP controlled-port check) apply cleanly to the local driver source but need a dedicated semantic/security review before adding (the 7.6.6.1 patch set differs from 7.6.7.3 and one WPS patch already conflicts with local fix `044`). The HNAT/ethernet set is 6.6-specific (~2.8k lines across 27 files); per the project's `driver-reuse-assessment.md` policy it must be re-derived item-by-item for 6.12, not copied wholesale.

### l1parser: [081bb31](https://github.com/chasey-dev/l1parser/commit/081bb31211efc74594d25bfd1bb5811f3408a205)

```
feat(ucode): add get all device map support
```
## About External Devices HNAT
> [!WARNING]
> Current HNAT support for external devices is basic and lack of complete test for various types. Please use with caution.

> [!IMPORTANT]
> Please keep interface `rxppd` in your bridge device (e.g. `br-lan`) while using external device HNAT.

### Support Matrix:
|               |  Ext as WAN   | Ext as LAN                |
|   :----:      |   :----:      | :----:                    |
|  **Ethernet** |      ✔️       |   ❌                     |
| **AP/ApCli**  |      ✔️       |   ⚠️(**Untested**)       |

## Acknowledgements
HNAT support for external devices is adapted from [Padavanonly's repo](https://github.com/padavanonly/immortalwrt-mt798x-6.6). 