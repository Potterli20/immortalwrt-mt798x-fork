# ImmortalWrt - MT798x

```
This repository is worked on ImmortalWrt with MTK OpenWrt Feeds patches imported.
```

## Commit Cutoff Revisions

### ImmortalWrt: [718b889](https://github.com/immortalwrt/immortalwrt/commit/718b8893212cf03a14e027f77668804df3d1949c)

```
Merge Official Source

Signed-off-by: Tianling Shen <cnsztl@immortalwrt.org>
```

Merged as `7377ae9621d02230a6f60e0d8438d49ecebf6fca` (`Merge ImmortalWrt 25.12 upstream (718b889321)`).

### MTK OpenWrt Feeds: [fed7034](https://github.com/mediatek/mtk-openwrt-feeds/commit/fed7034f0330ac62f9777396f0dd14e4bbca7ce8)

```
[kernel-6.12][common][mmc][Add emmc support for mt7986]
```

The current tree is based on chasey `25.12` @ `419ca3e139f3052a243fed30ae2795552910ac59` for MTK-side follow-up work, but its feed commits are based on kernel 6.12.118. Only the portable subset that applies cleanly to the local 6.12.121 tree has been imported; complex HNAT/QDMA/WED feed semantics are still pending a 6.12.121 rebase. See `driver-reuse-assessment.md` for the current porting status.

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