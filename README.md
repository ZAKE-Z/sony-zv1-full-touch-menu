# Sony ZV-1 原厂全触控菜单

> **已在 ZV-1 真机实测 · 功能完成度约 90%**
>
> 适用机型：初代 DSC-ZV1，固件 2.01。90% 是机主对功能完成度的估计，不代表测试通过率。

在原厂菜单上增加触控操作。轻点菜单行进入设置，左右滑动翻页，点选弹窗选项，轻点右下角返回。Fn 网格支持点选和进入子菜单。保留原厂按键和触摸事件处理，不依赖 SD Boot、蓝牙或额外的 Mods 菜单。

## 验证范围

| 项目 | 已有结果 |
| --- | --- |
| 机身 | 一台 ZV-1 2.01 已验证冷启动、真实触摸输入和菜单操作。V2 已完成机身写入与完整回读。 |
| 键盘 | V2 在 QEMU 中验证了删除、直接输入、取消。还需真机复测。 |
| 回放 | V2 双指缩放事件通过 Unicorn ARM 测试。实际照片上的缩放手感和兼容性仍待真机复测。 |
| 网络菜单 | 模拟器验证了手机控制、FTP 开关弹窗与返回。FTP 服务器配置等无法可靠识别的页面只提供返回。 |

这是原厂菜单的 WidgetSystem 扩展，与 ASTRA 菜单移植项目分开维护。**仓库不包含索尼固件、机身备份或真机刷写器。** 本地生成的库仅供离线验证，不能直接作为相机升级包使用。

## 编译和测试

使用 Linux、Python 3.11+、ARM GNU 交叉编译器和 binutils。参考编译器为 Debian `arm-linux-gnueabi-gcc 14.2.0`。工具不在 PATH 时，设置 `CROSS_COMPILE` 为带末尾短横线的工具链前缀。

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
.venv/bin/python -B src/touch/widget201.py
.venv/bin/python -B -m unittest discover -s tests -v
```

无需固件即可编译触控代码并运行 ARM 手势测试。没有本地固件时，镜像测试会跳过。

### 可选：验证自己的固件副本

将同一版本的 `libObj.so`、`viewUnified2.so` 和 `CautionConfig.so` 放在同一目录。`stock` 对应原厂版，`ftp` 对应特定的 FTP 测试组合，按实际来源二选一。`ftp` 不会解锁 FTP。

```bash
.venv/bin/python -B src/touch/widget201.py --profile stock --lib-dir /path/to/lib
.venv/bin/python -B -m unittest discover -s tests -v
```

[构建脚本](src/touch/widget201.py) 核对三份输入、输出 SHA-256，并验证能按字节还原原始库。输出仅保存在 `build/touch-native/widget201/`。校验不一致时，请核对固件来源与工具链，不要跳过校验。

## 源码

- [菜单手势与命中判断](src/mods/menu_touch_full/menu_touch_full.c)
- [原厂触摸事件转发](src/touch/native.c) · [WidgetSystem 入口](src/touch/widget201.c)
- [ARM 与 ELF 测试](tests/test_widget201.py) · [已有 QEMU 实例的触控回放](src/touch/replay_widget201.py)

相关项目：[A7C 全触控菜单（仅虚拟机验证）](https://github.com/ZAKE-Z/sony-a7c-full-touch-menu) · [QEMU 模拟器](https://github.com/ZAKE-Z/sony-zv1-a7c-qemu)

许可与署名见 [LICENSE](LICENSE) 和 [NOTICE](src/mods/menu_touch_full/NOTICE)。本项目与 Sony 官方无关。
