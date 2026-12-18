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