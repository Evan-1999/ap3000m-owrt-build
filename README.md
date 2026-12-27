# AP3000M 云编译方案包（VIKINGYFY owrt + 重写风扇 + QModem）

设备：AirPi AP3000M，16GB eMMC + 1GB RAM，软 PWM 风扇，鼎桥 MT5700M 模组，有 U-Boot。
源码：VIKINGYFY/immortalwrt `owrt` 分支（该仓库无 master 分支）。
目标名（已核实）：`mediatek/filogic` → `airpi_ap3000m`。

## 仓库结构

```
.github/workflows/build-ap3000m.yml   # 云编译 workflow
config/ap3000m.config                 # .config 种子配置
packages/                             # 初代重写的风扇三包（自带，不依赖外部仓库）
  kmod-airpi-gpio-fan/                #   内核驱动：hrtimer 软 PWM，默认 50% 保底
  airpi-fanctl/                       #   温控守护：阶梯调速+迟滞，失效满速
  luci-app-airpi-fancontrol/          #   LuCI 界面：需认证，无命令注入
FEEDS.md                              # feeds 说明（追加一条 QModem feed）
README.md                             # 本文件
```

插件只装 QModem（用户定版要求）：workflow 编译时按
[FUjr/QModem](https://github.com/FUjr/QModem) 官方方式追加 feed，
选中核心包 `qmodem` + 官方推荐的 JS 界面 `luci-app-qmodem-next`。
鼎桥 MT5700M-CN 在 QModem 支持列表中（USB ECM/NCM）。
无线由设备包（kmod-mt7915e + MT7981 固件）和 filogic 默认包
（wpad-openssl）保证，种子配置里显式列出供 workflow 校验。
其他可选插件一律不加。

## 使用方法（推到自己的 GitHub 仓库运行）

1. 在 GitHub 新建一个仓库（私有即可），把本目录全部文件推上去（注意 `.github/` 是隐藏目录，别漏）。
2. 仓库页 → Actions → 「Build AP3000M」→ Run workflow。
   - GPIO 选项：新内核选 540，旧内核选 483（不确定先选 540，刷完可在系统里改模块参数，不用重编）。
3. 等编译完成（首次可能 1–3 小时），在 run 页面底部下载 artifact `ap3000m-owrt-firmware`。
4. 解压得到 `*airpi*ap3000m*sysupgrade*.bin` 和 `sha256sums.txt`，先校验：
   `sha256sum -c sha256sums.txt`

## 刷机步骤

刷前准备：

- 备份现有配置：LuCI「系统 → 备份与升级」生成备份下载；记下 APN/拨号、Wi-Fi 名称密码。
- 备好回滚固件：当前能用的 sysupgrade 文件存一份在电脑上。
- 有线连接路由器，刷机期间不断电、不拔线。

刷入（二选一）：

- **LuCI 刷**：系统 → 备份与升级 → 刷写固件，上传 sysupgrade.bin，**取消勾选「保留设置」**（跨源码/跨方案必须不保留），确认后等 2–3 分钟自动重启。
- **U-Boot 刷**：见下方救砖步骤，同样上传 sysupgrade.bin。

刷后首次设置：

1. 电脑设自动获取 IP，浏览器打开后台（VIKINGYFY owrt 系默认多为 `192.168.10.1`，root 无密码；打不开先把网线换到另一个网口——owrt 分支与官方 master 的 LAN/WAN 定义相反）。
2. 立即设 root 密码、改 Wi-Fi 名称和密码。
3. 检查风扇：状态 → 风扇控制，应能看到占空比且风扇转动；SSH 验证：
   `cat /sys/kernel/airpi_fan/duty_cycle`，手动测试 `echo 255 > /sys/kernel/airpi_fan/duty_cycle`（满速）再恢复自动。
   若风扇不动，多半 GPIO 编号不对：改模块参数（540↔483）后 `rmmod airpi-gpio-fan && modprobe airpi-gpio-fan gpio=483`，确认后写进 `/etc/modules.d/` 对应文件持久化。
4. 配置模组：LuCI 里打开 QModem 页面，确认模组被识别（MT5700M，
   ECM/NCM 模式）、APN 正确，能拨号上网；无线设置里确认 2.4G/5G
   两个射频都在，改好 SSID 和密码。

## U-Boot 救砖

刷坏或进不了系统时：

1. 电脑网线接路由器，电脑设静态 IP（恢复页地址有两种说法，取决于引导环境，先试 A 不行试 B）：
   - A：电脑 `192.168.88.2/255.255.255.0`，浏览器开 `http://192.168.88.1`（OpenWrt 主线 AP3000M 支持 PR 给的方法，网线接 1GbE 口）
   - B：电脑 `192.168.1.2/255.255.255.0`，浏览器开 `http://192.168.1.1`
2. 按住 Reset 上电约 5–8 秒松开，进入 U-Boot Web 恢复页。
3. 上传备好的 sysupgrade 固件（回滚包或新包），等待自动重启，期间不断电。
4. 重启后电脑改回自动获取 IP，再进后台。

## 已知注意

- 本包未实际触发编译验证，首次运行如报错，把 Actions 日志发给初代排查；
  workflow 会校验目标、风扇三包、QModem、无线驱动是否被 defconfig 保留，
  并守卫禁止 luci-app-mt5700 和旧版 QModem 界面混入。
- GPIO 编号仍待确认：owrt 分支是新内核（config-6.18），大概率 540；
  刷前在现系统 SSH 执行 `cat /sys/kernel/debug/gpio` 把输出发给初代可定准，
  不确认也可先选 540，刷完风扇不动再按上面步骤改模块参数，不用重编。
- QModem 支持列表含 MT5700M-CN（ECM/NCM）只代表有对应配置，
  不等于维护者实机验证过本机组合；拨号异常先看 QModem 日志和
  `logread`，把输出发给初代。
- 风扇无测速引脚，只有设定占空比；温控只读 CPU 温度。
- EEPROM/factory 分区：已在 ImmortalWrt 上正常运行的机器不要动 factory 分区。
