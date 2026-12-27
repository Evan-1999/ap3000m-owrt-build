# Feeds 说明

源码用 VIKINGYFY/immortalwrt `owrt` 分支自带 feeds，只追加一条 QModem feed：

```sh
cd openwrt
echo 'src-git qmodem https://github.com/FUjr/QModem.git;main' >> feeds.conf.default
./scripts/feeds update -a
./scripts/feeds install -a
```

（owrt 分支自带 feeds.conf.default 里没有 qmodem，已核实，2026-12-27。）

| 包 | 来源 | 放入方式 |
|---|---|---|
| kmod-airpi-gpio-fan / airpi-fanctl / luci-app-airpi-fancontrol | 本仓库 `packages/`（初代重写版） | workflow 里 `cp -r` 到 `openwrt/package/` |
| qmodem + luci-app-qmodem-next | https://github.com/FUjr/QModem （main 分支） | 上面的 feed 行，`feeds install -a` 后由 `.config` 选中 |

注意：

- QModem 核心包是 `qmodem`，界面用官方推荐的纯 JS 版 `luci-app-qmodem-next`
  （自带依赖 qmodem-smsd、sms-forwarder-next）。旧版 Lua 界面
  `luci-app-qmodem` 不要同装，两套主界面冲突。
- 鼎桥 MT5700M-CN 在 QModem 支持列表中，标注 USB ECM/NCM；
  数据面驱动 kmod-usb-net-cdc-ether（ECM）/ kmod-usb-net-cdc-ncm（NCM）
  和 AT 串口驱动已在种子配置里显式选中，qmodem 的 DEPENDS 也会自动带上
  usb-serial、cdc-mbim、rndis 等一整套。
- 种子配置里把 qmodem 的 QMI 驱动选成 generic（上游
  kmod-usb-net-qmi-wwan），不用厂商 out-of-tree QMI 驱动
  （kmod-qmi_wwan_q/f/s）；MT5700M 走 ECM/NCM，QMI 实际用不上，
  这样少编三个外部驱动。加密反馈 qmodem-seal 也关了，保持精简。
- 不要再装 luci-app-mt5700 等其他模组管理程序：同一 AT 串口只能一个
  程序独占，workflow 有守卫检查，`.config` 里出现它会直接失败。
- 无线不需要额外 feed：设备包自带 kmod-mt7915e + kmod-mt7981-firmware +
  mt7981-wo-firmware，filogic 默认包自带 wpad-openssl 和 luci；
  种子配置里显式列出仅为让 workflow 校验。
- 若以后想加其他 feed 包，在 `feeds.conf.default` 追加 `src-git` 行后
  重新 `feeds update/install`，并在 `config/ap3000m.config` 里加对应
  `CONFIG_PACKAGE_*=y`。
