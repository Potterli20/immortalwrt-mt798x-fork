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

### GRETAP fill-forward-path port (2026-12-23)

Comparing the feed's `25.12/files/target/linux/mediatek/patches-6.12` against this tree (feed has 345 files, local 557) showed exactly one applicable missing patch: `999-tnl-09-gretap-add-fill-forward-path.patch`. The local tree already carried the same series (`999-tnl-07` L2TP and `999-tnl-08` PPTP `fill_forward_path`, both byte-identical to the feed) but not the GRETAP member. The remaining feed-only entries are already covered by prior decisions (`999-eth-56/57/59/60`, `999-eth-58` xfrm hook, `999-ephy-*`, `999-dsa-02`, `999-dts-16`); see AGENTS.md.

`tnl-09` depends on a new `DEV_PATH_GRETAP` enum value, so `999-net-02-netdevice-add-npu-device-path-type.patch` was advanced from v3 to the feed's v4 (one added enum line plus the changelog entry; no other content change). The patch was then re-derived for this tree: the feed's second hunk assumes a `gre_tap_netdev_ops` without the GRE flow-offload hooks that the local `999-tnl-02` adds, so its context now includes the `#if IS_ENABLED(CONFIG_NF_FLOW_TABLE)` / `.ndo_flow_offload_check` block, and both hunk headers were re-based onto the tree state produced by `tnl-02`.

Verification: clean `linux-6.12.123.tar.xz` extraction, replayed the affected subsets in dictionary order — `tnl-02` → `tnl-09` for `net/ipv4/ip_gre.c` (applied with **no offset and no fuzz**; the callback lands between `gre_tap_init()` and `gre_tap_netdev_ops`, `.ndo_fill_forward_path` sits before the flow-offload block), and `999-eth-52`/`999-hnat-03`/`999-net-01`/`999-net-02`(dslite,npu)/`999-net-03`/`999-net-04` for `include/linux/netdevice.h` (all applied, final enum order `… MTK_WDMA, L2TP, PPTP, GRETAP`). No full build or hardware validation is claimed for this addition.

### mt_wifi + HNAT hardening ports (2026-12-23)

Upstream re-check (2026-12-23): ImmortalWrt `openwrt-25.12` is still `8801380bef` (already merged), chasey `25.12` moved only to `6b6cb49719c` (dropbear CVE batch already covered by our dropbear 2026.95, plus a chasey-only `910-signkey` patch), MTK feeds `main` advanced `a675a949` → `73cec6695fab` (15 commits, 13 already present or not applicable to this variant), Yuzhii `openwrt-24.10-6.6` is at `7eeb5d777f`, DOITfit `mtwifi-7.6.7.3` at `1052e6470b`, and padavanonly (repo renamed to `immortalwrt-mt798x-mtwifi`) now carries a **25.12 + kernel 6.12** branch `openwrt-25.12-flowoffload-mtwifi` @ `9a6875de8cb`. 6.12.123 is still the latest 6.12.y stable, so no kernel bump.

mt_wifi (`patches-7673/068`–`071`; driver unchanged at 7.6.7.3 / `mt79xx_20250408-705eb4.tar.xz`):

- `068-release-sae-instance-on-entry-delete.patch` — `MacTableDeleteEntry()` releases the station's SAE instance (before, only the teardown path in `ap.c` did), and `delete_saeinstance_entry()` requires a live instance plus, when the entry still has a `wdev`, a BSSID match, so a station on one BSS cannot tear down the same peer's SAE exchange on another BSS and a stale slot no longer stops the scan.
- `069-owe-dh-ie-null-argument-guard.patch` — `build_owe_dh_ie()` rejects NULL `pentry`/`buf` before taking `&pentry->SecConfig.owe`; the local group/public-key validation (stricter than the upstream variant, which only checked for NULL) is kept.
- `070-skip-ack-cts-timeout-on-disabled-band.patch` — `set_datcfg_ack_cts_timeout()` skips bands with `ack_cts_enable[idx] == FALSE` instead of calling `set_ack_timeout_mode_byband()`, which refuses the write and logs one error per timeout register on every interface init.
- `071-require-running-wps-session-for-wsc-capable.patch` — a station is only marked WSC capable while a WPS session is actually running (`bWscTrigger`, set on PBC/PIN start and cleared on stop/disable/timeout), so a WPS IE can no longer skip RSNIE validation on a WPA2 BSS that has WPS enabled but idle. The WPS OUI comparison is length-checked (`eid_ptr->Len >= 4`), `MBSSID[func_tb_idx]` is bounds-checked, and the cfg80211 override requires the same session state. Ported from padavanonly `031-security-limit-wps-enrollment` (`711843c0f6`) and adapted to the association-state snapshot/restore of local `044` instead of stacking the upstream `CLEAR_SEC_AKM` branch.

HNAT driver source (`target/linux/mediatek/files-6.12/drivers/net/ethernet/mediatek/mtk_hnat/hnat.c`):

- FOE table walks in `entry_delete_by_mac()`, `entry_delete_by_ip()`, `entry_delete_by_bssid_wcid()` and both `hnat_flow_entry_teardown_*()` now use the runtime `hnat_priv->foe_etry_num`. `hnat_start()` halves `foe_etry_num` whenever the DMA allocation fails and allocates `foe_table_cpu[]` / `foe_flow[]` from the final value, so the compile-time `DEF_ETRY_NUM` bound walked past the end of the DMA tables. Same change as MTK feed `be5b8837`.
- `ppe_busy_wait()` polls `PPE_GLO_CFG` with `readl_poll_timeout(..., 20, 1000000)` instead of a 10 ms `mdelay` loop, and `hnat_stop()` returns `int`: when the PPE is still busy it logs and returns **without freeing the FOE/MIB DMA tables** (hardware may still be walking them), and after a successful free `foe_mib_cpu[ppe_id]` / `acct[ppe_id]` are NULLed. Re-derived from padavanonly `9999-12-mtk-hnat-wait-idle-before-ppe-disable` (`c377f2a926`), whose register sequence targets their 6.6 `MTK_HNAT_V4` variant; both local call sites (probe error path, `hnat_remove()`) ignore the return value.

Deliberately not ported, with the evidence that decided it: MTK feed `999-eth-56` (per-SoC QDMA queue count + paging conflicts with the local `999-zzz-5113` 64-queue design and the paging already folded into `999-eth-90`; adding it breaks `999-eth-90`/`91`/`zzz-5110`/`zzz-5113`), `999-eth-57` (needs `eth-56`'s `MTK_QDMA_NUM_QUEUES` form), `999-eth-58` (the RX-side `mtk_crypto_set_dec_secpath` hook has no driver-side implementation here, so it would be dead code), `999-eth-59` (keeps the PPE running while all Ethernet ports are down and requires re-deriving local `999-eth-91`), `999-eth-60` (`mtk_handle_pinfo_irq` only runs for `MT7987_CAPS`, adds a forced SER plus unbounded `pr_warn` on attacker-triggerable events, and pushes `999-hnat-02` to fuzz 2), `999-ephy-as21xxx-03` (no board in this tree references AS21xxx), `999-ephy-en8811h-01/02` (reverted on purpose by `18e4ff6854d`/`1f3aff09138` after a BPI R3 Mini LED regression), `999-dsa-02-add-an8855-dsa-downstream` (conflicts with the local upstream-airoha + netlink design; `changesmiaddr` belongs to that driver), `999-dts-16-…-remove-spi-ipm-design-compatible` (opposite of the local alignment to the generic `mediatek,spi-ipm`), and chasey's dropbear `910-signkey-fix-use-of-rsa-sha2-256-pubkeys` (with `DROPBEAR_RSA_SHA1=0` it only relaxes the client's signature-type equality check when `rsa-sha2-256` was negotiated).

Verification: the mt_wifi series is unchanged at the driver level (`74/74` patches applied, including the four new ones plus the local `900`/`901`); `make package/mtk/drivers/mt_wifi/{clean,compile}` gives 0 errors and 0 warnings and produces `kmod-mt_wifi-6.12.123.7.6.7.3-r1.apk` containing `mt_wifi.ko`. The HNAT edits live in `files-6.12` (not in any patch), so the kernel ordered replay is unaffected: **1073/1073, 0 rejects, 0 failed hunks** on a clean 6.12.123 tree, and the replayed tree carries both changes. Full `make -j6 world` on 6.12.123: **`BUILD_EXIT=0`** (2026-12-23, log `.buildlogs/full-6.12.123-hnat-wps-20261223-115856.log`, 0 fatal lines, 10 warnings — all pre-existing initramfs `INITRAMFS_SOURCE`/`RD_*` kconfig override notices, 70 sysupgrade images, 69 initramfs images, 134 `6.12.123` apks, no 6.12.122 leftovers under `bin/`). Staged rootfs contains `mt_wifi.ko`, `mtk_warp.ko`, `mtk_warp_proxy.ko`, `conninfra.ko` and `mtkhnat.ko`, and the built `mtkhnat.ko` contains the new `PPE%u still busy, retaining DMA tables` message. Real-hardware validation is still **not** claimed.

### Vendor WARP offload port (2026-12-23)

Ported padavanonly's vendor-WARP data path from `immortalwrt-mt798x-mtwifi` branch `openwrt-25.12-flowoffload-mtwifi` (`9999-z--ppe-warp.patch`, mt_wifi `043-ppe-warp.patch`, warp `002-ppe-warp.patch`). Vendor WARP does not use the native WED flow references, so the PPE gets its own bridge: the WiFi driver stores `{entry, reason, magic}` in the skb headroom of recycled RX buffers, the SoC driver publishes its PPE instance under RCU for the WiFi RX path, and flow installation is allowed without WED. `CONFIG_NET_MEDIATEK_PPE_WARP` is mutually exclusive with `CONFIG_NET_MEDIATEK_SOC_WED`, and the filogic target now enables the former instead of the latter.

Kernel — `target/linux/mediatek/patches-6.12/999-ppe-46-mtk_ppe-support-vendor-warp-offload.patch`:

- New `CONFIG_NET_MEDIATEK_PPE_WARP` plus `include/linux/mtk_ppe_wifi.h`, which carries `struct mtk_warp_rx_meta` (`u16 entry; u8 reason; u8 magic;`) and the `mtk_warp_rx_save()` / `mtk_warp_rx_writable()` helpers. `MTK_WARP_RX_MAGIC` is `0x78`, the same value the WED path uses for WED0.
- `NET_MEDIATEK_SOC_WED` gains a prompt while keeping `default y if NET_MEDIATEK_SOC != n`. As a bare `def_bool` the symbol has no prompt, so kconfig silently ignores `# CONFIG_NET_MEDIATEK_SOC_WED is not set` and the new symbol can never be enabled; `make olddefconfig` on the merged fragment was used to confirm the fix.
- `mtk_ppe_offload.c`: `mtk_flow_get_wdma_info()` also succeeds when only WARP is enabled, and in the WED branch the QDMA queue is derived from the conntrack mark when `qos_toggle == 1` (mirroring the non-WED path) instead of relying on a WED flow index.
- `mtk_eth_soc.c`: `wifi_ppe0` is published with `rcu_assign_pointer()` (`mtk_wifi_ppe_set()`, cleared with an `synchronize_rcu()` on reset and remove), `mtk_ppe_wifi_rx_check()` validates the headroom tuple and reason before calling `mtk_ppe_check_skb()`, and remove cancels the reset monitor/pending work first. One deliberate divergence from upstream: the export is `EXPORT_SYMBOL` rather than `EXPORT_SYMBOL_GPL`, because this tree builds mt_wifi as a `Proprietary` module and modpost rejects GPL-only symbols from it (`GPL-incompatible module mt_wifi.ko uses GPL-only symbol 'mtk_ppe_wifi_rx_check'`).
- `999-wed-07-mtk-wed-add-hwpath-wmm-support.patch` was re-derived: its `mtk_flow_get_wdma_info()` rewrite keeps the new two-line WED/WARP guard as context (hunk counts adjusted), otherwise it rejects after `999-ppe-46`.

mt_wifi — `package/mtk/drivers/mt_wifi/patches-7673/072-ppe-warp.patch` (upstream `043`, applied to pristine `mt79xx_20250408-705eb4.tar.xz` plus the local series):

- New `mt_wifi/include/warp_tx.h` with `client_tx_allowed()` / `client_fill_txinfo()`, shared by `warp_proxy.c` and the new `ndo_fill_forward_path` implementation in `rt_linux.c` (`mtwifi_fill_forward_path()`, gated on `WHNAT_SUPPORT && CONFIG_NET_MEDIATEK_PPE_WARP`).
- `hif_pci.c` `gen_tuple()` reserves and clears the WARP headroom (`BUILD_BUG_ON(SKB_BUF_HEADROOM_RSV < sizeof(struct mtk_warp_rx_meta))`), `rt_profile.c` dispatches `mtk_ppe_wifi_rx_check()` for `RX_PPE_VALID` frames, and `cmm_data.c` retypes software A-MSDU subframes so they cannot reuse a stale FOE tuple.

warp — `package/mtk/drivers/warp/patches/010-ppe-warp.patch` (upstream `002`, minus hunks already carried by local `008`/`009`/`099-1`):

- `warp_entry.tx_state` (`WARP_DOWN` / `WARP_RINGS` / `WARP_TX_ACTIVE`) tracks ring/DMA/SER state, `warp_get_tx_wed_idx()` exports the safe WED index to the WiFi driver, and `wifi_rx_tuple_add()` is rerouted to `mtk_warp_rx_save()` under `CONFIG_NET_MEDIATEK_PPE_WARP` (the WED/FOE implementation stays in the `#else`).

Config: `target/linux/mediatek/filogic/config-6.12` sets `CONFIG_NET_MEDIATEK_PPE_WARP=y` and `# CONFIG_NET_MEDIATEK_SOC_WED is not set`; the other subtargets keep WED as before (no package references the WED module).

Verification: clean-tree ordered replay **1075/1075 patches, 0 rejects, 0 failed hunks** (the kernel series grew by one and `999-wed-07` was refreshed); mt_wifi `75/75` and warp `13/13` patches replay cleanly on pristine sources. `make -j6 target/linux/compile` on a fresh kernel tree exits 0 with `CONFIG_NET_MEDIATEK_PPE_WARP=y` in `include/config/auto.conf` and `mtk_ppe_wifi_rx_check` in `System.map`; `make -j6 package/mtk/drivers/{warp,mt_wifi}/compile` then builds `kmod-warp-6.12.123.20250408-r1.apk` / `kmod-mt_wifi-6.12.123.7.6.7.3-r1.apk` with 0 warnings, where `mtk_warp.ko` exports `warp_get_tx_wed_idx`/`wifi_rx_tuple_add` and `mt_wifi.ko` references `mtk_ppe_wifi_rx_check`/`warp_get_tx_wed_idx` as undefined symbols resolved by the kernel and the warp module. Real-hardware validation is still **not** claimed.

### ImmortalWrt upstream sync (2026-12-23)

Re-researched all upstream sources over SSH (`git@github.com`, with `gh-proxy.org` for the API): only `immortalwrt/immortalwrt` advanced, from `8801380bef7` to `8ad73ba681c` ("projectsmirrors: drop dead kernel mirror", including `d277e48250 Merge Official Source` and the `OpenWrt v25.12.7` config-default commits). Unchanged since the last check: chasey `25.12` (`6b6cb49719c`), padavanonly `openwrt-24.10-6.6` (`c377f2a9263`), Yuzhii (`7eeb5d777f`), MTK feeds `main` (`73cec6695fab`), DOITfit `mtwifi-7.6.7.3` (`1052e6470b`) and padavanonly `openwrt-25.12-flowoffload-mtwifi` (`9a6875de8cb`). The 48 new commits on `openwrt-25.12` were enumerated with a blob-less clone of the branch and triaged by target applicability.

Ported:

- Build system: `include/image.mk` (the three apk fixes — do not ignore `apk del` errors, do not delete unknown packages, `--no-scripts` moved into the `apk_target` definition), `include/image-commands.mk` (skip Linksys factory padding when `PAGESIZE` is unset), and `include/package-pack.mk` (the revert of the extra `openwrt:section`/`openwrt:cpe` apk tags: released 25.12.0–25.12.6 image builders parse `apk query --fields tags | grep openwrt:abiversion` and break on the multi-tag line).
- Network/Wi-Fi behaviour: `wifi-scripts` no longer applies proxy ARP to WDS clients (`wireless-device.uc` `ap` detection), `umbim` registers the peer DNS servers via `proto_add_dns_server()` instead of injecting them into the interface config, and `base-files` keeps `device` when migrating a bridge so netifd does not detach an empty bridge.
- Security patch sets: hostapd gains `040`–`043` (PMK/AKMP match, SAE H2E NULL deref, AMPE MIC length, RADIUS Message-Authenticator) with `050` dropped and `190/600/601/763/803` refreshed (release 11); dnsmasq gains `028`–`036` with `100/200` refreshed (release 6); procd hotplug hardening (`0001`/`0002`/`0004`/`0005`), ustream-ssl (`001`/`002`) and uclient read buffer (`001`) are new patch directories; dropbear enables ECC P-521 by default.

Deliberately not ported, each with a reason:

- Other targets / unused packages: `mpc85xx` (Turris, p2020), `ipq806x` (FAP-421E, mr52), `realtek` rtl931x PCS, the `airoha` DT-overlay/i2c series and `package/kernel/mt76` (this tree has no mt76 package).
- `iwinfo` `c67b30a5` → `fddb8642`: this tree carries the local mtk backend (`BACKENDS="nl80211 mtk"`, the `libl1parser` dependency and `0002-support-mt798x.patch`); upstream's newer Makefile drops both.
- `nat46` `adb2f72e` → `14efd846`: source-version bump needs a tarball that is not vendored in `dl/`, and the deleted `001-nat46-netdev-use-netns_immutable…patch` is already carried locally as `100-netns-immutable-6.12.114.patch`.
- `ca-certificates` 20261130: same reason (no tarball in `dl/`); stays on 20260816-r2 with the idempotent-`mkdir` fix.
- `package/kernel/linux/Makefile` `SCAN_DEPS` change (`286a9f1`): the local `SUBTARGET_MODULES` already expands to `target/linux/<subtarget>/modules.mk` and `target/linux/feeds/<subtarget>/modules.mk`.
- `scripts/projectsmirrors.json`: keeps the intentional local mirror order (USTC first, NJU second, iscas demoted after repeated timeouts).
- `target/linux/generic/pending-6.12/151-net-bridge-…patch`: the local copy uses `n->ha` (the 6.12 `neighbour` API); the upstream tip carries the older `ha` form.
- `OpenWrt v25.12.7` version/config-default commits (`9b2171e`, `28b2ec1`): not adopted so the fork keeps its own version identity.

Verification: `make package/{libs/uclient,libs/ustream-ssl,system/procd,network/services/dnsmasq,network/services/hostapd,network/config/wifi-scripts,base-files,network/utils/umbim,network/services/dropbear}/{clean,compile} V=s` all exit 0, with no `.rej` files in any of their build directories (log `.buildlogs/upstream-port-20261223.log`; `base-files` and `umbim` were re-run cleanly after a transient disk-full during packaging). No kernel patch or config change was involved, so the 6.12.123 replay baseline is untouched. Real-hardware validation is still **not** claimed.

### chasey `25.12-dev-wifi7` follow-up ports (2026-12-23)

Re-researched every tracked upstream plus four newly listed sources. The main branches are unchanged: ImmortalWrt `openwrt-25.12` = `8ad73ba681c` (already merged), chasey `25.12` = `7e9c221aed5a` (fully merged), MTK feeds `main` = `73cec6695fab`, padavanonly `c377f2a9263` / `9a6875de8cb`, Yuzhii `7eeb5d777f`, DOITfit `1052e6470b`; kernel 6.12.123 is still the latest 6.12.y stable. Newly examined: chasey's `25.12-dev-wifi7` (`c98177b34b3`), Yuzhii's `immortalwrt-mt798x-hanwckf` (default branch `openwrt-21.02`), `fanchmwrt/fanchmwrt` (`fanchmwrt-25.12.7`) and Yuzhii's `bl-mt798x-dhcpd` (master `1d9922ed`).

Ported from `25.12-dev-wifi7` (generic pieces only):

- `target/linux/mediatek/filogic/config-6.12`: `CONFIG_PHY_MTK_PCIE=y` (`029d868824f`). The tree already carries the mt7987 PCIe lane-mux provider (`999-phy-01-mediatek-phy-mtk-pcie-add-mt7987-pcie-lane-mux-support.patch`) and its `pcie-phy` dts node (`999-dts-15`), but the driver was disabled, so the provider never registered and PCIe probe deferred forever waiting for it.
- `package/mtk/applications/mtk-smp/files/smp.sh`: synced to the wifi7 tip (net effect of `8457dff84e0` + `a21fdaab624`; the local file was byte-identical to chasey `25.12` beforehand). Adds `MT7990_whnat()` for mt7987/mt7988 (four RX rings, per-SoC USB IRQs), a third GMAC (`ethif3`), `dev00`/`dev01`/`dev02` l1dat zone naming with fallback to `dev1`…`dev3`, and the triple-core fix that moves RX ring3 / three-band Ethernet TX off the nonexistent CPU3.
- `wifi-scripts`: `e076a0b80d3` (mask `up`/`pending`/`retry_setup_failed` when the radio is disabled), `a96564abc4d` (handler timeout 30 s → 120 s), `6aeb1b38dd5` (station pairwise/group cipher selection for GCMP-256 and CCMP-256), `7fbefade17c` (`sae_groups` schema + supplicant passthrough) and `e20772f9387` (omit WPA-PSK for WPA2-PSK with required MFP on `mtwifi`; WPA-PSK-SHA256 is still added by the `ieee80211w` branch).

Evaluated and not ported:

- `47d71fe6e90` selects `CONFIG_MEDIATEK_NETSYS_V3` and disables V2 globally for filogic. In `hnat.h` the two are compile-time alternatives (`#if defined(CONFIG_MEDIATEK_NETSYS_V3)` / `#elif defined(...V2)`), and this tree's seed devices are mt7981/mt7986, whose HNAT path is V2, so flipping the whole subtarget needs hardware validation on those SoCs first.
- `977e46cf478` (mt7987 USB3 dts restore) is already present locally through the feed-imported `mt7987.dtsi` (`mediatek,u3p-dis-msk = <0x0>` plus the `tphyu3port0` PHY reference).
- `84a67323387` (mt7987/mt7988a HNAT dts), `84d7880b0f5` (Tenda BE12 Pro), `f52f468fea4` (drop mt799x mt76 packages) and `047034bd5d1` (build the 2.5G PHY driver as a module) target mt7987/mt7988 or the mt_wifi7 setup, none of which are in the seed device set.
- `8855f7b65e8` / `29d0d65f210` (mtwifi-cfg-ucode): the local ucode/schema lineage differs (`wpad.uc` absent; `dat-defs.json` and `wireless.iface.json` already diverged), so they need manual reconciliation rather than a patch apply.
- warp BM ring shrink (`4cdae1f4568`, `25648e5d5fd`): different patch numbering and lineage from this tree's vendor-WARP series.
- `hanwckf` default `openwrt-21.02`: its remaining commits touch `files-5.4` / `patches-5.4` only; the SAEnguine and iwinfo items are already covered.
- `bl-mt798x-dhcpd`: standalone ATF/U-Boot builder (vendor U-Boot 20250711, older than this tree's 2025.10) providing a failsafe web UI and DHCPD; its WMA301 v2.0 128/256 MiB NAND layouts are already represented by local dts variants. Not integrated as a whole, but its generic fixes were audited against the full history: three patches were ported to `package/boot/uboot-mediatek/patches/511`–`513` (mt7981 pinctrl register maps + MT798x `MTK_PINCTRL_V1`; env/mtd stale-`mtdids` heal for NMBM→raw migration; mt7531/7988 PHY power on/off). Its spinand parameter changes, failsafe/DHCPD stack and `board/mediatek/common` helpers were deliberately not ported (already upstream or vendor-only).
- `fanchmwrt`: fork-specific `package/fcm/*` stack; its generic commits are already in ImmortalWrt or rejected above (`151-net-bridge` keeps the 6.12 `n->ha` form).

Verification: clean-tree ordered replay still **1075/1075 patches, 0 rejects** (no kernel patch changed). `make -j6 target/linux/compile` exits **0**; the regenerated kernel `.config` contains `CONFIG_PHY_MTK_PCIE=y`, `include/config/auto.conf` matches, and `drivers/phy/mediatek/phy-mtk-pcie.o` builds (log `.buildlogs/kernel-pcie-20261223.log`). `sh -n smp.sh` passes, the modified wifi-scripts schema is valid JSON, and `make package/mtk/applications/mtk-smp/{clean,compile}` / `make package/network/config/wifi-scripts/{clean,compile}` both exit 0 with no `.rej` (logs `.buildlogs/wifi7-followup-{smp,wifiscripts}-20261223.log`). `make package/boot/uboot-mediatek/{clean,compile}` also exits **0**, all **32** device U-Boots built, no `.rej` (log `.buildlogs/uboot-final-20261223.log`); applied sources spot-checked for 511–513 (mt7981 pin 9 group 5, pin 11 IES `0x20`, pin 44 SMT `0x70`, pins 3/4 drive step 3, pins 11/13/23 bank `0x10`, `.rev = MTK_PINCTRL_V1` on mt7981/7986/7987/7988, the env/mtd heal branch, and bare-port PHY power in mt7531/mt7988). Real-hardware validation is still **not** claimed.

### MTK feed hnat audit + U-Boot ports (2026-12-25)

Second 12-25 pass. Everything was read over SSH (`git ls-remote git@github.com:...`), which is far more reliable than `gh-proxy.org` here.

**Upstream re-check**: nothing moved. chasey `25.12` = `0d8b624d6d33`, `25.12-dev-wifi7` = `c98177b34b33`, padavanonly (both repos) unchanged including `openwrt-25.12-flowoffload-mtwifi` = `9a6875de8cb`, ImmortalWrt `openwrt-25.12` = `8ad73ba681c`, Yuzhii `openwrt-24.10-6.6` = `512bff4d53f4`, MTK feeds `main` = `4ee9f9640bc0` / `git01` = `526e416e20e`, DOITfit `mtwifi-7.6.7.3` = `1052e6470b`, fanchmwrt `fanchmwrt-25.12.7` = `d293361eba8e`, bl-mt798x-dhcpd `master` = `1d9922ed6b47`. kernel.org still lists 6.12.123 and 7.3.11 as the latest point releases of their series, so no kernel bump.

**Feed hnat delta, measured exactly**: our 6.12 hnat sources were last synced from feed `08196fa6e5d3` (2026-10-09, recorded in `9d84d5071e1`) plus a manual follow-up to `c2b24b4806e` (`fad9473703c`). Since then feed `main` touched the 6.12 hnat driver in **12 commits**, a net +564/−328 across 6 files. Three were already ported (`4ee9f964`, `c2b24b4`, `be5b8837`); five more are ported in this round:

- `6bfc95b742f` — the kernel netlink `RTM_NEWNEIGH` polling socket is replaced by a switchdev notifier, so `br_fdb_update()`'s `SWITCHDEV_FDB_DEL_TO_DEVICE` event queues the FOE delete on an ordered workqueue (`struct hnat_roam_work` added to `hnat.h`).
- `80305a5a000` — a per-PPE BIND bitmap makes `entry_delete_by_mac()` walk only bound entries. Every path that puts an entry into BIND in our baseline was checked: `hnat_foe_entry_commit()` (`state == BIND`), both direct assignments in `hnat_bind_crypto_entry()` (they funnel into `hnat_foe_entry_commit(foe, &entry, BIND)`), the `foe->udib1.state` copy in `skb_to_hnat_info()` (also through commit) and `mtk_464xlat_fill_info1()` (bit set by `mtk_464xlat_post_process()` after the memcpy). The one exception is `hnat_static_entry_write()`, which memcpys a debugfs-built entry straight into the FOE table; feed `main` has zero `foe_bind_bitmap_set` hits in `hnat_debugfs.c`, so this is an upstream gap and is kept as-is. Local adaptation: our 12-23 change made `hnat_stop()` return early while the PPE is busy and keep the DMA tables, so the bitmap is freed on the same path as the FOE table and is retained together with it.
- `ea0e568e7a5` — `entry_detail()` no longer hides the raw FOE dump behind `debug_level >= 2` and formats it through `scnprintf()`; `hnat_static_entry_write()` no longer forces `debug_level = 7`.
- `73c90fec010` — `mtk_hnat_dscp_update()` is rewritten to read the DS field via `hnat_get_hdr_protocol()` (tunnel/inner headers), covers DS-Lite/MAP-E/6RD/464XLAT, takes `entry_lock` and only rewrites entries that are still bound.
- `a50e2e2c455` — per-PPE `atomic64_t` hash-collision counters behind a `hash_collision_en` switch (off by default).

Still open, with reasons: `2e76f78fd91` (two-layer VLAN refactor: +390 driver lines plus five `999-hnat-0x` patch updates, changes DSA special-tag encoding and L2_BRIDGE VLAN field addressing, and depends on `d8140210256`); `d8140210256` (pppoe_bridge rule engine plus debugfs node, 447 lines, adds a `hnat_pppoe_bridge_allowed()` gate in the binding path — after this round only its `hnat.h` prototype hunk fails, because `foe_bind_bitmap_set()` was inserted there, so it needs a re-derive); `5b1915d8255` (PPE index in the hnat descriptor, also touches `999-eth-91`, changes `skb_hnat_ppe()` tree-wide — a no-op on mt7981/7986, a real change on mt7988); `da4e3560a3e` (PPPQ for multiple DSA switches and MxL862xx, needs `999-eth-56/-57` and `dsa_queue_*` which this tree does not carry). On the patch side three more commits stack onto the feed's `999-eth-91` (`5ec35e8c3d0`, `4da8f23cdf7`, `b1a72ada35d`); ours is a local re-derivation, so any of them needs a re-derive plus a full replay re-check. Verified as *already present* (no action needed): `5f17aeebafd`, `22213a321b6`, `33c8cb9f2f5`, `a15454c888f`, `4a54f5b760d`, `103eb0e4ef5`, `faf71807366`, `1f00a0353d4`, `d5f5b85a241`, `80992389800`, `9084a64e606`, `be1f083b701`, `1a5f36b967f`, `cf3b4c32f06`, `f789c4f5625`, `c20069b5fff`, `739b12eefe2`, `f63b7f94c00`; feed's `999-tnl-92` is only a naming difference from our `999-tnl-02` (same content, 6 hunk-offset lines). **Warning**: `cf3b4c32f06` must never be forward-applied — its first hunk would define two functions twice.

`git01` (a second feed branch) has nothing portable: `526e416e20e4` (HIGH, PPE offload fails after an FE reset), `e3bd0ccbfd5` (keep-alive packet leak), `b63b583ec3e` (HIGH, `pskb_expand_head` headroom corruption), `d5f5b85a241` and `80992389800` are all already present here and in feed `main` (`MTK_FE_RESET_NAT_DONE`/`hnat_warm_init()`, `!skb_shared(skb) && !skb_cow_head(skb, 0)`, the `skb_headroom(skb) >= FOE_INFO_LEN` guard in `999-hnat-12`, `dsa_user_dev_check`, `return IRQ_NONE`). hanwckf's `M6PH-v7672` gained 11 commits, none portable (21.02/5.4 tree, GCC 11, out-of-tree an8811, and ruijie rg-x60-new which we already carry); the new `openwrt-21.02` `patches-7672/024-fix-saenguine` (52 hunks) is covered by our `patches-7673/042..072`, mostly more strictly.

**U-Boot** (bl-mt798x-dhcpd, full history compared against 2025.10 plus our 500–513): three generic fixes ported as `514`/`515`/`516` — `env_mtd_load()` no longer calls `put_mtd_device()` on an unassigned `mtd_env` (a `BUG_ON` crash on exactly the error path our own `512` targets), `mt7988_phy_setting()` restores PHY page 0 on exit, and `mtk-sd`'s `MIN_BUS_CLK` goes 200000 → 260000 (with a 48 MHz input clock the floor is 2930 Hz, which stalls eMMC initialisation for seconds; this closes the gap previously parked as "needs a board-level reason" — the nine eMMC boards in this tree are that reason). `mt7531_phy_setting()` has the same page-0 pattern but would be a new local patch, so it is left alone. bl `master` has not moved; `old-version` (`f53dc6c2da8b`) is a maintenance branch for the old bootloaders with nothing portable.

Verification: clean 6.12.123 ordered replay **1075/1075, 0 rejects** (no kernel patch changed — all hnat work is in `files-6.12`); the mtk_hnat driver was compiled inside that replayed tree with our `config-6.12` set and `CONFIG_NET_MEDIATEK_HNAT=m` (plus `NETFILTER_ADVANCED`/`NF_CONNTRACK_ZONES`, which `kmod-nf-conntrack` enables in a real build): 7 objects and `LD [M] mtkhnat.o`, **0 errors and no compiler warnings** (module linking was not attempted because modpost needs the full kernel symvers). Clean `u-boot-2025.10` ordered replay **154/154, 0 rejects**; `514` applies with a +28 line offset and no fuzz, `515`/`516` with no offset and no fuzz, and all three changes were confirmed in the replayed tree. No full build and no hardware validation is claimed; `CONFIG_NET_MEDIATEK_HNAT` stays off in `config-6.12` and in all seeds.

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