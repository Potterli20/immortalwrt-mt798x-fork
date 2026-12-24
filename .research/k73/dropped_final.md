# Dropped in final replay convergence (Linux 7.3)

| Patch | Reason |
|---|---|
| 740-net-pcs-mtk_lynxi-add-mt7987-support | 7.3 turned pcs-mtk-lynxi.c into a library (mtk_pcs_lynxi_create/destroy); probe/of_match gone and mt7987 needs a new SoC/DMA-data entry in mtk_eth_soc.c. No series patch supplies that; adding one is a driver redesign. |
| 999-dsa-01-mt7530_mdio-add-individual-polarity-control-for-SGMII | Relies on mt7530 SGMII polarity APIs removed/reworked in 7.3; requires a new implementation, not a context rebase. |
| 999-tnl-01-mtk-tunnel-offload-support | Adds flow_offload_hw_path fields; 7.3 replaced the struct with flow_offload_tunnel and dropped ndo_flow_offload_check. The vendor mtk_hnat stack still uses the old API, so this whole family needs a redesign for 7.3. |
