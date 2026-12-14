# 固件下载

- 百度网盘下载链接： https://pan.baidu.com/s/58gyG8VDoNhlgQ8YTPVsrtg



# 固件开发

## 方式一：wsl编译

```bash
# 安装发行版。并启动
wsl --install -d Ubuntu-22.04

```

增加缓冲区大小

![image-20261208200759907](../0.Docs/img/image-20261208200759907.png)

2.WSL 内部：基础环境准备

```bash
# 更新源
sudo apt update && sudo apt upgrade -y
# 基础工具
sudo apt install -y curl git ca-certificates
```

选择一个目录作为 `SDK` 的存放目录，进入这个目录，并运行以下命令：

```bash
curl -fsSL https://wiki.lckfb.com/storage/scripts/TaishanPi-manifests/install | bash -s -- -b linux/tspi-3-260402 -m github
curl -fsSL https://wiki.lckfb.com/storage/scripts/TaishanPi-manifests/install | bash -s -- -b linux/tspi-3-260402 -m gitee
```

中国用户网络访问 `GitHub` 不稳定时，将命令最后面的 `-m github` 替换为 `-m gitee` 即可走中国境内 `Gitee` 镜像。



## 搭建编译环境

- Ubuntu22（虚拟机：ubuntu22.04.4_init-泰山派）
- `16核的CPU`
- `编译安卓系统至少32GB的内存，不够就增加交换区`
- `300GB+的存储空间`

```bash
# 1. 停用当前的 swap（可选）
sudo swapoff -a

# 2. 创建一个 20GB 的大文件（确保你的虚拟机硬盘剩余空间大于 32GB）
sudo dd if=/dev/zero of=/swapfile bs=1G count=30

# 3. 设置正确的权限
sudo chmod 600 /swapfile

# 4. 将其格式化为 swap 格式
sudo mkswap /swapfile

# 5. 启用该 swap
sudo swapon /swapfile

# 6. 查看是否生效（看下 Swap 这一行的 Total 是否变成 30GB+）
free -m
```



## 编译linux

Buildroot、Debian12、Ubuntu24 系统的SDK是一体的，一个 Linux SDK 里面包含了多个系统，根据选择配置编译不同的系统。

### 下载源码SDK

SDK说明

- Linux内核版本：`6.1.99`
- 设备树：`TaishanPi-3-Linux/kernel-6.1/arch/arm64/boot/dts/rockchip/tspi-3m-rk3576.dts`
- 内核配置文件：`rockchip_linux_defconfig`（Debian12）

**远程仓库同步源码：**

安装相关依赖:

```bash
sudo apt update && sudo apt install -y sudo curl ssh
```

[可选]设置`sudo`免密登录：

```bash
sudo sed -i -e '/\%sudo/ c \%sudo ALL=(ALL) NOPASSWD: ALL' /etc/sudoers && \
  sudo usermod -a -G sudo $USER
```

选择一个目录作为 `SDK` 的存放目录，进入这个目录，并运行以下命令：

```bash
curl -fsSL https://wiki.lckfb.com/storage/scripts/TaishanPi-manifests/install | bash -s -- -b linux/tspi-3-260402 -m github
curl -fsSL https://wiki.lckfb.com/storage/scripts/TaishanPi-manifests/install | bash -s -- -b linux/tspi-3-260402 -m gitee
```

中国用户网络访问 `GitHub` 不稳定时，将命令最后面的 `-m github` 替换为 `-m gitee` 即可走中国境内 `Gitee` 镜像。

### 编译全量镜像

- `tspi_3m_rk3576_debian_bookworm_desktop_defconfig`：Debian12
- `tspi_3m_rk3576_ubuntu_noble_gnome_defconfig`：使用 `GNOME` 桌面环境的配置文件，系统更加美观，功能更丰富，但是对系统资源的占用也更高。
- `tspi_3m_rk3576_ubuntu_noble_xubuntu_defconfig`：使用 `Xubuntu` 桌面环境的配置文件，系统界面相对简洁，功能相对较少，但是对系统资源的占用也更低。

```bash
cd TaishanPi-3-Linux

# 选择配置文件：device/rockchip/.chips/rk3576/文件夹下的所有配置文件
# 根据用户的选择写入 /output/.config
# 3.Debian12
# 4.5.Ubuntu24
./build.sh lunch
3

# 一键开始编译全部
./build.sh all

# 最终完成目录
$ ls -l rockdev
boot.img           oem.img        rootfs.img  update.img
MiniLoaderAll.bin  parameter.txt  uboot.img   userdata.img
```

注意：编译命令根据 `output/.config` 中的配置，进行选择性编译，自动生成成品镜像`update.img`。

### 编译内核

```bash
./build.sh kernel

# 最终完成目录
$ ls -l kernel-6.1/boot.img 
-rw-rw-r-- 1 zml zml 46335488  5月 12 10:05 kernel-6.1/boot.img
```



## 编译Android14

### 下载源码SDK

SDK说明

- Linux内核版本：`6.1.99`
- 设备树：`TaishanPi-3-Linux/kernel-6.1/arch/arm64/boot/dts/rockchip/tspi-3m-rk3576.dts`
- 内核配置文件：`u-boot/configs/rk3576_defconfig`
- `kernel-6.1/kernel/configs/android-14.config` 
- `kernel-6.1/arch/arm64/configs/rk3576.config`
- `kernel-6.1/arch/arm64/configs/rockchip_defconfig`：官方文档没说，但是还有这个配置文件

**远程仓库同步源码：**

安装相关依赖:

```bash
sudo apt update && sudo apt install -y sudo curl ssh
```

[可选]设置`sudo`免密登录：

```bash
sudo sed -i -e '/\%sudo/ c \%sudo ALL=(ALL) NOPASSWD: ALL' /etc/sudoers && \
  sudo usermod -a -G sudo $USER
```

选择一个目录作为 `SDK` 的存放目录，进入这个目录，并运行以下命令：

```bash
curl -fsSL https://wiki.lckfb.com/storage/scripts/TaishanPi-manifests/install | bash -s -- -b android14/tspi-3-260416 -m github
curl -fsSL https://wiki.lckfb.com/storage/scripts/TaishanPi-manifests/install | bash -s -- -b android14/tspi-3-260416 -m gitee
```

中国用户网络访问 `GitHub` 不稳定时，将命令最后面的 `-m github` 替换为 `-m gitee` 即可走中国境内 `Gitee` 镜像。

### 编译全量镜像

```bash
cd TaishanPi-3-Android14/

# 设置环境变量
source build/envsetup.sh

# 选择配置文件
lunch tspi_3m-user
lunch tspi_3m-userdebug		# 有root、有串口输入

# 一键开始编译全部
-U ：编译 u-boot
-K ：编译 Kernel
-A ：编译 android
-u ：生成 update.img
-p ：编译 packages 并将包安装至镜像中
-C = build kernel with Clang
-d ：指定编译内核所使用的设备树(DTS)文件名
-o = build OTA package
-v = build android with 'user' or 'userdebug'
-V = build version
-J = build jobs
-S = spl-new
./build.sh -UKAup -J$(nproc)

# 最终完成目录
ls -l rockdev/Image-tspi_3m/update.img
# WSL2路径
\\wsl.localhost\Ubuntu-22.04\home\zml\TaishanPi-3-Android14\rockdev\Image-tspi_3m

# 指定使用 tspi-3m-rk3576.dts 编译内核
./build.sh -K -d tspi-3m-rk3576
```

### 编译内核

```bash
source build/envsetup.sh
lunch tspi_3m-userdebug	

# 配置交叉编译工具链路径
export PATH=prebuilts/clang/host/linux-x86/clang-r487747c/bin:$PATH

# 定义alias命令
alias msk='make CROSS_COMPILE=aarch64-linux-gnu- LLVM=1 LLVM_IAS=1'

# 编译
msk ARCH=arm64 rockchip_defconfig android-14.config rk3576.config && \
msk ARCH=arm64 BOOT_IMG=../rockdev/Image-tspi_3m/boot.img tspi-3m-rk3576.img -j$(nproc)
```

全量编译可以通过，但是单独编译内核报错

```
FAILED: ninja: unknown target 'android-14.config'
10:32:51 ninja failed with: exit status 1

#### failed to build some targets (14:26 (mm:ss)) ####
```



## Android添加屏幕旋转

屏幕旋转测试

```bash
adb shell

wm fixed-to-user-rotation enabled
# 0 = 0°
# 1 = 90°
# 2 = 180°
# 3 = 270°
wm user-rotation lock 2

# 关闭自动旋转
settings put system accelerometer_rotation 0
# 设置旋转方向
settings put system user_rotation 0
settings put system user_rotation 1
settings put system user_rotation 2
# 获取旋转方向
settings get system user_rotation
说明已经写入 /data/system/users/0/settings_system.xml（Android 14 实际由 SettingsProvider 管理）。
```

添加旋转快捷按钮

```bash
cd TaishanPi-3-Android14
gedit frameworks/base/packages/SystemUI/src/com/android/systemui/qs/tiles/RotationLockTile.java
```

```java
/*
 * Copyright (C) 2014 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.android.systemui.qs.tiles;

import static android.hardware.SensorPrivacyManager.Sensors.CAMERA;

import static com.android.systemui.statusbar.policy.RotationLockControllerImpl.hasSufficientPermission;

import android.content.Intent;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.hardware.SensorPrivacyManager;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.provider.Settings.Secure;
import android.service.quicksettings.Tile;
import android.view.View;
import android.widget.Switch;
import android.hardware.display.DisplayManager;
import android.view.Display;
import android.view.IWindowManager;
import android.view.WindowManagerGlobal;
import android.view.Surface;
import com.android.internal.view.RotationPolicy;
import androidx.annotation.Nullable;

import com.android.internal.logging.MetricsLogger;
import com.android.internal.logging.nano.MetricsProto.MetricsEvent;
import com.android.systemui.R;
import com.android.systemui.dagger.qualifiers.Background;
import com.android.systemui.dagger.qualifiers.Main;
import com.android.systemui.plugins.ActivityStarter;
import com.android.systemui.plugins.FalsingManager;
import com.android.systemui.plugins.qs.QSTile.BooleanState;
import com.android.systemui.plugins.statusbar.StatusBarStateController;
import com.android.systemui.qs.QSHost;
import com.android.systemui.qs.QsEventLogger;
import com.android.systemui.qs.SettingObserver;
import com.android.systemui.qs.logging.QSLogger;
import com.android.systemui.qs.tileimpl.QSTileImpl;
import com.android.systemui.statusbar.policy.BatteryController;
import com.android.systemui.statusbar.policy.RotationLockController;
import com.android.systemui.statusbar.policy.RotationLockController.RotationLockControllerCallback;
import com.android.systemui.util.settings.SecureSettings;

import javax.inject.Inject;

/** Quick settings tile: Rotation **/
public class RotationLockTile extends QSTileImpl<BooleanState> implements
        BatteryController.BatteryStateChangeCallback {

    public static final String TILE_SPEC = "rotation";

    private static final String EMPTY_SECONDARY_STRING = "";

    private final Icon mIcon = ResourceIcon.get(com.android.internal.R.drawable.ic_qs_auto_rotate);
    private final RotationLockController mController;
    private final SensorPrivacyManager mPrivacyManager;
    private final BatteryController mBatteryController;
    private final SettingObserver mSetting;
    private final boolean mAllowRotationResolver;

    @Inject
    public RotationLockTile(
            QSHost host,
            QsEventLogger uiEventLogger,
            @Background Looper backgroundLooper,
            @Main Handler mainHandler,
            FalsingManager falsingManager,
            MetricsLogger metricsLogger,
            StatusBarStateController statusBarStateController,
            ActivityStarter activityStarter,
            QSLogger qsLogger,
            RotationLockController rotationLockController,
            SensorPrivacyManager privacyManager,
            BatteryController batteryController,
            SecureSettings secureSettings
    ) {
        super(host, uiEventLogger, backgroundLooper, mainHandler, falsingManager, metricsLogger,
                statusBarStateController, activityStarter, qsLogger);
        mController = rotationLockController;
        mController.observe(this, mCallback);
        mPrivacyManager = privacyManager;
        mBatteryController = batteryController;
        int currentUser = host.getUserContext().getUserId();
        mSetting = new SettingObserver(
                secureSettings,
                mHandler,
                Secure.CAMERA_AUTOROTATE,
                currentUser
        ) {
            @Override
            protected void handleValueChanged(int value, boolean observedChange) {
                // mHandler is the background handler so calling this is OK
                handleRefreshState(null);
            }
        };
        mBatteryController.observe(getLifecycle(), this);
        mAllowRotationResolver = mContext.getResources().getBoolean(
                com.android.internal.R.bool.config_allowRotationResolver);
    }

    @Override
    protected void handleInitialize() {
        mPrivacyManager.addSensorPrivacyListener(CAMERA, mSensorPrivacyChangedListener);
    }

    @Override
    public void onPowerSaveChanged(boolean isPowerSave) {
        refreshState();
    }

    @Override
    public BooleanState newTileState() {
        return new BooleanState();
    }

    @Override
    public Intent getLongClickIntent() {
        return new Intent(Settings.ACTION_AUTO_ROTATE_SETTINGS);
    }

@Override
protected void handleClick(@Nullable View view) {
    try {
        IWindowManager wm =
                WindowManagerGlobal.getWindowManagerService();

        int currentRotation =
                mContext.getDisplay().getRotation();

        int nextRotation =
                (currentRotation + 1) & 0x3;

        wm.setFixedToUserRotation(
                Display.DEFAULT_DISPLAY,
                IWindowManager.FIXED_TO_USER_ROTATION_ENABLED);

        RotationPolicy.setRotationLockAtAngle(
                mContext,
                true,
                nextRotation);

        refreshState();

    } catch (Exception e) {
        //Log.e(TAG, "rotation failed", e);
    }
}

    @Override
    public CharSequence getTileLabel() {
        return getState().label;
    }

    @Override
    protected void handleUpdateState(BooleanState state, Object arg) {
        final boolean rotationLocked = mController.isRotationLocked();

        final boolean powerSave = mBatteryController.isPowerSave();
        final boolean cameraLocked = mPrivacyManager.isSensorPrivacyEnabled(CAMERA);
        final boolean cameraRotation = mAllowRotationResolver &&
                !powerSave && !cameraLocked && hasSufficientPermission(mContext)
                        && mController.isCameraRotationEnabled();
        state.value = true;
        //state.label = mContext.getString(R.string.quick_settings_rotation_unlocked_label);
        state.label = "Rotate";
        state.icon = ResourceIcon.get(R.drawable.qs_auto_rotate_icon_off);
        state.contentDescription = getAccessibilityString(rotationLocked);
        //if (!rotationLocked) {
        //    state.secondaryLabel = cameraRotation ? mContext.getResources().getString(
        //            R.string.rotation_lock_camera_rotation_on)
        //            : EMPTY_SECONDARY_STRING;
        //    state.icon = ResourceIcon.get(R.drawable.qs_auto_rotate_icon_on);
        //} else {
        //    state.secondaryLabel = EMPTY_SECONDARY_STRING;
        //}
	int rotation = mContext.getDisplay().getRotation();

	switch(rotation) {
	case Surface.ROTATION_0:
	    state.secondaryLabel = "0°";
	    break;

	case Surface.ROTATION_90:
	    state.secondaryLabel = "90°";
	    break;

	case Surface.ROTATION_180:
	    state.secondaryLabel = "180°";
	    break;

	case Surface.ROTATION_270:
	    state.secondaryLabel = "270°";
	    break;

	default:
	    state.secondaryLabel = "";
	    break;
	}
        state.stateDescription = state.secondaryLabel;

        state.expandedAccessibilityClassName = Switch.class.getName();
        state.state = Tile.STATE_ACTIVE;
    }

    @Override
    protected void handleDestroy() {
        super.handleDestroy();
        mSetting.setListening(false);
        mPrivacyManager.removeSensorPrivacyListener(CAMERA, mSensorPrivacyChangedListener);
    }

    @Override
    public void handleSetListening(boolean listening) {
        super.handleSetListening(listening);
        mSetting.setListening(listening);
    }

    @Override
    protected void handleUserSwitch(int newUserId) {
        mSetting.setUserId(newUserId);
        handleRefreshState(null);
    }

    public static boolean isCurrentOrientationLockPortrait(RotationLockController controller,
            Resources resources) {
        int lockOrientation = controller.getRotationLockOrientation();
        if (lockOrientation == Configuration.ORIENTATION_UNDEFINED) {
            // Freely rotating device; use current rotation
            return resources.getConfiguration().orientation
                    != Configuration.ORIENTATION_LANDSCAPE;
        } else {
            return lockOrientation != Configuration.ORIENTATION_LANDSCAPE;
        }
    }

    @Override
    public int getMetricsCategory() {
        return MetricsEvent.QS_ROTATIONLOCK;
    }

    /**
     * Get the correct accessibility string based on the state
     *
     * @param locked Whether or not rotation is locked.
     */
    private String getAccessibilityString(boolean locked) {
        return mContext.getString(R.string.accessibility_quick_settings_rotation);
    }

    private final RotationLockControllerCallback mCallback = new RotationLockControllerCallback() {
        @Override
        public void onRotationLockStateChanged(boolean rotationLocked, boolean affordanceVisible) {
            refreshState(rotationLocked);
        }
    };

    private final SensorPrivacyManager.OnSensorPrivacyChangedListener
            mSensorPrivacyChangedListener =
            (sensor, enabled) -> refreshState();
}
```



### 单独编译内核

```bash
source build/envsetup.sh
lunch tspi_3m-userdebug
./build.sh -K -J$(nproc)
```

编译完成之后提示`Make image failed!`，但是`boot.img`是编译成功的。

```bash
... ...
[100% 259/259] Target boot debug image: out/target/product/tspi_3m/boot-debug.img

#### build completed successfully (03:49 (mm:ss)) ####

make and copy android images
TARGET_PRODUCT=tspi_3m
TARGET_BASE_PARAMETER_IMAGE==device/rockchip/common/baseparameter/v2.0/baseparameter.img
TARGET_AUTO_PQ_IMAGE==
HIGH_RELIABLE_RECOVERY_OTA=
BOARD_AVB_ENABLE=false
system filesysystem is ext4
create dtbo.img...
cp: cannot stat '/home/zml/Documents/TaishanPi-3-Android14/out/target/product/tspi_3m/rebuild-dtbo.img': No such file or directory
Make image failed!
```

```bash
dtbo.img：设备树镜像
vbmeta.img：存放启动分区的校验签名信息
boot.img：linux内核镜像（包含设备树信息）

# 查看下文件更新时间，确保是刚编译完成的。
find . -name dtbo.img -o -name vbmeta.img -o -name boot.img -o -name rebuild-dtbo.img | xargs ls -lh

# 最终内核文件路径，out路径下的boot.img是正确的， kernel-6.1下的体积小一点，无法启动。
ll out/target/product/tspi_3m/boot.img
ll kernel-6.1/boot.img
-rw-rw-r-- 1 zml zml 39047168  8月  4 10:54 kernel-6.1/boot.img

# WSL2路径
\\wsl.localhost\Ubuntu-22.04\home\zml\TaishanPi-3-Android14\out\target\product\tspi_3m
```



### 单独编译apk

```bash
source build/envsetup.sh
lunch tspi_3m-userdebug
m SystemUI -j$(nproc)

# 最终编译文件
ls -l out/target/product/tspi_3m/system_ext/priv-app/SystemUI/SystemUI.apk

# 打开目录
nautilus out/target/product/tspi_3m/system_ext/priv-app/SystemUI/
```

### 烧录测试

单独测试apk需要root权限，tspi_3m-userdebug的镜像才支持，tspi_3m-user镜像只能全量编译测试。

```powershell
adb root
adb remount

adb push \
out/target/product/tspi_3m/system_ext/priv-app/SystemUI/SystemUI.apk \
/system_ext/priv-app/SystemUI/

adb reboot
```



## 添加外设

### 1.修改设备树

#### 添加08121D屏幕设备树

gedit kernel-6.1/arch/arm64/boot/dts/rockchip/tspi-3m-rk3576.dts

```c
// 确保这两个是注释的
// #include "tspi-3m-rk3576-dsi-c41409463.dtsi"
// #include "tspi-3m-rk3576-dsi-c42388916.dtsi"

// 增加08121d屏幕设备树
#include "tspi-3m-rk3576-dsi-ankefang08121d.dtsi"
```

增加子设备树节点，复制如下内容到tspi-3m-rk3576-dsi-ankefang08121d.dtsi并保存。

touch kernel-6.1/arch/arm64/boot/dts/rockchip/tspi-3m-rk3576-dsi-ankefang08121d.dtsi

gedit kernel-6.1/arch/arm64/boot/dts/rockchip/tspi-3m-rk3576-dsi-ankefang08121d.dtsi

```json
/********************************************************************
 * SPDX-License-Identifier: (GPL-2.0+ OR MIT)
 * 
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd.
 * Copyright (c) 2026 LCKFB <lckfb@sz-jlc.com>
 *********************************************************************
 * Wiki-(Chinese)：https://wiki.lckfb.com/
 * Wiki-(English)：https://wiki.lckfb.com/en/
 *********************************************************************/

/*-----------------------------------------------------------
 * Backlight Control Node
 * backlight: PWM backlight control, supports 255 brightness levels
 * compatible: Uses pwm-backlight driver
 * pwms: PWM controller and channel configuration
 * brightness-levels: Brightness level table
 * default-brightness-level: Default brightness level
 *-----------------------------------------------------------*/
/ {
	backlight: backlight {
		compatible = "pwm-backlight";
		pwms = <&pwm2_8ch_2 0 25000 0>;
		brightness-levels = <
			  0  20  20  21  21  22  22  23
			 23  24  24  25  25  26  26  27
			 27  28  28  29  29  30  30  31
			 31  32  32  33  33  34  34  35
			 35  36  36  37  37  38  38  39
			 40  41  42  43  44  45  46  47
			 48  49  50  51  52  53  54  55
			 56  57  58  59  60  61  62  63
			 64  65  66  67  68  69  70  71
			 72  73  74  75  76  77  78  79
			 80  81  82  83  84  85  86  87
			 88  89  90  91  92  93  94  95
			 96  97  98  99 100 101 102 103
			104 105 106 107 108 109 110 111
			112 113 114 115 116 117 118 119
			120 121 122 123 124 125 126 127
			128 129 130 131 132 133 134 135
			136 137 138 139 140 141 142 143
			144 145 146 147 148 149 150 151
			152 153 154 155 156 157 158 159
			160 161 162 163 164 165 166 167
			168 169 170 171 172 173 174 175
			176 177 178 179 180 181 182 183
			184 185 186 187 188 189 190 191
			192 193 194 195 196 197 198 199
			200 201 202 203 204 205 206 207
			208 209 210 211 212 213 214 215
			216 217 218 219 220 221 222 223
			224 225 226 227 228 229 230 231
			232 233 234 235 236 237 238 239
			240 241 242 243 244 245 246 247
			248 249 250 251 252 253 254 255
		>;
		default-brightness-level = <200>;
	};
};


/*-----------------------------------------------------------
 * PWM Controller Node
 * pwm2_8ch_2: Multi-channel PWM, backlight control
 * status: Enable
 * pinctrl-0: Bind PWM output pin
 *-----------------------------------------------------------*/
&pwm2_8ch_2 {
	status = "okay";
	pinctrl-0 = <&pwm2m3_ch2>;
};

/*-----------------------------------------------------------
 * MIPI DSI Display Interface Main Node
 * dsi: Main MIPI DSI hardware node
 * status: Enable
 * ports: DSI and display panel interconnection
 *-----------------------------------------------------------*/
&dsi {
	status = "okay";
	// rockchip,lane-rate = <1000>;
	dsi_panel: panel@0 {
		status = "okay";
		compatible = "simple-panel-dsi";
		reg = <0>;
		backlight = <&backlight>;
        // power-supply = <&mipi_dsi_power>;
		reset-gpios = <&gpio2 RK_PB4 GPIO_ACTIVE_LOW>;

		reset-delay-ms = <30>;
		enable-delay-ms = <100>;
		prepare-delay-ms = <20>;
		unprepare-delay-ms = <20>;
		disable-delay-ms = <20>;
		init-delay-ms = <10>;

		// width-mm = <74>;
		// height-mm = <133>;

		dsi,flags = <(MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST |
			      MIPI_DSI_MODE_LPM | MIPI_DSI_MODE_NO_EOT_PACKET)>;
		dsi,format = <MIPI_DSI_FMT_RGB888>;
		dsi,lanes  = <4>;

		panel-init-sequence = [
			//08121D
			39 00 04 FF 98 81 03
			15 00 02 01 00
			15 00 02 02 00
			15 00 02 03 57
			15 00 02 04 D3
			15 00 02 05 00
			15 00 02 06 11
			15 00 02 07 08
			15 00 02 08 00
			15 00 02 09 00
			15 00 02 0a 3F
			15 00 02 0b 00
			15 00 02 0c 00
			15 00 02 0d 00
			15 00 02 0e 00
			15 00 02 0f 3F
			15 00 02 10 3F
			15 00 02 11 00
			15 00 02 12 00
			15 00 02 13 00
			15 00 02 14 00
			15 00 02 15 00
			15 00 02 16 00
			15 00 02 17 00
			15 00 02 18 00
			15 00 02 19 00
			15 00 02 1a 00
			15 00 02 1b 00
			15 00 02 1c 00
			15 00 02 1d 00
			15 00 02 1e 40
			15 00 02 1f 80
			15 00 02 20 06
			15 00 02 21 01
			15 00 02 22 00
			15 00 02 23 00
			15 00 02 24 00
			15 00 02 25 00
			15 00 02 26 00
			15 00 02 27 00
			15 00 02 28 33
			15 00 02 29 33
			15 00 02 2a 00
			15 00 02 2b 00
			15 00 02 2c 00
			15 00 02 2d 00
			15 00 02 2e 00
			15 00 02 2f 00
			15 00 02 30 00
			15 00 02 31 00
			15 00 02 32 00
			15 00 02 33 00
			15 00 02 34 00
			15 00 02 35 00
			15 00 02 36 00
			15 00 02 37 00
			15 00 02 38 78
			15 00 02 39 00
			15 00 02 3a 00
			15 00 02 3b 00
			15 00 02 3c 00
			15 00 02 3d 00
			15 00 02 3e 00
			15 00 02 3f 00
			15 00 02 40 00
			15 00 02 41 00
			15 00 02 42 00
			15 00 02 43 00
			15 00 02 44 00
			15 00 02 50 00
			15 00 02 51 23
			15 00 02 52 45
			15 00 02 53 67
			15 00 02 54 89
			15 00 02 55 ab
			15 00 02 56 01
			15 00 02 57 23
			15 00 02 58 45
			15 00 02 59 67
			15 00 02 5a 89
			15 00 02 5b ab
			15 00 02 5c cd
			15 00 02 5d ef
			15 00 02 5e 00
			15 00 02 5f 0D
			15 00 02 60 0D
			15 00 02 61 0C
			15 00 02 62 0C
			15 00 02 63 0F
			15 00 02 64 0F
			15 00 02 65 0E
			15 00 02 66 0E
			15 00 02 67 08
			15 00 02 68 02
			15 00 02 69 02
			15 00 02 6a 02
			15 00 02 6b 02
			15 00 02 6c 02
			15 00 02 6d 02
			15 00 02 6e 02
			15 00 02 6f 02
			15 00 02 70 14
			15 00 02 71 15
			15 00 02 72 06
			15 00 02 73 02
			15 00 02 74 02
			15 00 02 75 0D
			15 00 02 76 0D
			15 00 02 77 0C
			15 00 02 78 0C
			15 00 02 79 0F
			15 00 02 7a 0F
			15 00 02 7b 0E
			15 00 02 7c 0E
			15 00 02 7d 08
			15 00 02 7e 02
			15 00 02 7f 02
			15 00 02 80 02
			15 00 02 81 02
			15 00 02 82 02
			15 00 02 83 02
			15 00 02 84 02
			15 00 02 85 02
			15 00 02 86 14
			15 00 02 87 15
			15 00 02 88 06
			15 00 02 89 02
			15 00 02 8A 02
			39 00 04 FF 98 81 04
			15 00 02 6E 3B
			15 00 02 6F 57
			15 00 02 3A 24
			15 00 02 8D 1F
			15 00 02 87 BA
			15 00 02 B2 D1
			15 00 02 88 0B
			15 00 02 38 01
			15 00 02 39 00
			15 00 02 B5 07
			15 00 02 31 75
			15 00 02 3B 98
			39 00 04 FF 98 81 01
			15 00 02 22 0A
			15 00 02 31 09
			15 00 02 35 07
			15 00 02 53 88
			15 00 02 55 84
			15 00 02 50 86
			15 00 02 51 82
			15 00 02 60 10
			15 00 02 62 00
			15 00 02 A0 00
			15 00 02 A1 12
			15 00 02 A2 1F
			15 00 02 A3 12
			15 00 02 A4 16
			15 00 02 A5 29
			15 00 02 A6 1E
			15 00 02 A7 1F
			15 00 02 A8 7E
			15 00 02 A9 1B
			15 00 02 AA 28
			15 00 02 AB 6D
			15 00 02 AC 19
			15 00 02 AD 18
			15 00 02 AE 4C
			15 00 02 AF 1E
			15 00 02 B0 23
			15 00 02 B1 52
			15 00 02 B2 6D
			15 00 02 B3 3F
			15 00 02 C0 00
			15 00 02 C1 12
			15 00 02 C2 20
			15 00 02 C3 10
			15 00 02 C4 13
			15 00 02 C5 27
			15 00 02 C6 1B
			15 00 02 C7 1D
			15 00 02 C8 75
			15 00 02 C9 1F
			15 00 02 CA 28
			15 00 02 CB 68
			15 00 02 CC 1A
			15 00 02 CD 18
			15 00 02 CE 4D
			15 00 02 CF 25
			15 00 02 D0 2E
			15 00 02 D1 53
			15 00 02 D2 60
			15 00 02 D3 3F
			39 00 04 FF 98 81 00
			15 00 02 35 00
			05 78 01 11
			05 14 01 29
		];

		panel-exit-sequence = [
			05 00 01 28
			05 00 01 10
		];

		disp_timings0: display-timings {
			native-mode = <&dsi_timing0>;
			dsi_timing0: timing0 {
				//08121D
				clock-frequency = <75000000>;   //akiva
				hactive = <800>;
				vactive = <1280>;
				hfront-porch = <52>;   //akiva
				hsync-len = <8>;      //akiva
				hback-porch = <24>;    //akiva
				vfront-porch = <80>;   //akiva
				vsync-len = <20>;       //akiva
				vback-porch = <80>;    //akiva
				hsync-active = <0>;
				vsync-active = <0>;
				de-active = <0>;
				pixelclk-active = <0>;
			};
		};

		ports {
			#address-cells = <1>;
			#size-cells = <0>;

			port@0 {
				reg = <0>;
				panel_in_dsi: endpoint {
					remote-endpoint = <&dsi_out_panel>;
				};
			};
		};
	};

	ports {
		#address-cells = <1>;
		#size-cells = <0>;

		port@1 {
			reg = <1>;
			dsi_out_panel: endpoint {
				remote-endpoint = <&panel_in_dsi>;
			};
		};
	};
};

/*-----------------------------------------------------------
 * DSI Display Routing Node
 * route_dsi: Display video channel routing, VP2 output connected to DSI
 *-----------------------------------------------------------*/
&route_dsi {
	status = "okay";
	connect = <&vp2_out_dsi>;
};

/*-----------------------------------------------------------
 * DSI Display Path Configuration Description
 * dsi_in_vp0: Supports up to 4K@120Hz (main channel)
 * dsi_in_vp1: Supports up to 2560x1600@60Hz (secondary channel)
 * dsi_in_vp2: Supports up to 1920x1080@60Hz (third channel)
 * Can select which path to enable according to actual needs to save resources
 * dsi_in_vopl: VOPL Lite video pipeline, special purpose
 *-----------------------------------------------------------*/
&dsi_in_vp0 {
	status = "disabled";
};

&dsi_in_vp1 {
	status = "disabled";
};

&dsi_in_vp2 {
	status = "okay";
};

&dsi_in_vopl {
	status = "disabled";    // Disable third display path
};

/*-----------------------------------------------------------
 * VP2 Video Path Node
 * status: Enable VP2 as video source for DSI
 *-----------------------------------------------------------*/
&vp2 {
	status = "okay";
};

/*-----------------------------------------------------------
 * Touch Node
 *-----------------------------------------------------------*/
&i2c0 {
    pinctrl-names = "default";
	pinctrl-0 = <&i2c0m1_xfer>;
	clock-frequency = <400000>;
	status = "okay";

	ts@5d {
		compatible = "goodix,gt9xx";
		reg = <0x5d>;

		//akiva
		tp-size = <970>;
		max-x = <800>;
		max-y = <1280>;
		irq-gpios = <&gpio0 RK_PC5 IRQ_TYPE_LEVEL_LOW>;
        reset-gpio = <&gpio0 RK_PD0 GPIO_ACTIVE_LOW>;
	};
};
```

#### 添加电池设备树

gedit kernel-6.1/arch/arm64/boot/dts/rockchip/tspi-3m-rk3576-40pin.dtsi

```json
# 使用I2C7的方案，方便排针引线
&i2c7 {
	/* Pin 3/5: I2C7_M1 (enabled)
	 * Conflicts: UART3_M0, SPI3_MOSI/CLK_M0
	 */
	status = "okay";
	pinctrl-names = "default";
	pinctrl-0 = <&i2c7m1_xfer>;
	clock-frequency = <400000>;
};
# 将i2c7节点信息替换为如下内容
&i2c7 {
	/* Pin 3/5: I2C7_M1 (enabled)
	 * Conflicts: UART3_M0, SPI3_MOSI/CLK_M0
	 */
	status = "okay";
	pinctrl-names = "default";
	pinctrl-0 = <&i2c7m1_xfer>;
	clock-frequency = <100000>;
	sw6208: battery@3c {
		compatible = "ismartware,sw6208";
		reg = <0x3c>;
		status = "okay";
	};
};
/* 为I2C提供内部上拉 */
&pinctrl {
	i2c7 {
		/omit-if-no-ref/
		i2c7m1_xfer: i2c7m1-xfer {
			rockchip,pins =
				/* i2c7_scl_m1 */
				<3 RK_PA0 11 &pcfg_pull_up>,
				/* i2c7_sda_m1 */
				<3 RK_PA1 11 &pcfg_pull_up>;
		};
    };
};

# 原来I2C8的方案，已弃用
&i2c8 {
	/* Pin 27/28: I2C8_M2 (enabled)
	 * Conflicts: UART7_M0
	 */
	status = "okay";
	pinctrl-names = "default";
	pinctrl-0 = <&i2c8m2_xfer>;
	clock-frequency = <400000>;
};
# 将i2c8节点信息替换为如下内容
&i2c8 {
	/* Pin 27/28: I2C8_M2 (enabled)
	 * Conflicts: UART7_M0
	 */
	status = "okay";
	pinctrl-names = "default";
	pinctrl-0 = <&i2c8m2_xfer>;
	clock-frequency = <400000>;
	sw6208: battery@3c {
		compatible = "ismartware,sw6208";
		reg = <0x3c>;
		status = "okay";
	};
};
/* 为I2C提供内部上拉 */
&pinctrl {
	i2c8 {
		/omit-if-no-ref/
		i2c8m2_xfer: i2c8m2-xfer {
			rockchip,pins =
				/* i2c8_scl_m2 */
				<2 RK_PB6 11 &pcfg_pull_up>,
				/* i2c8_sda_m2 */
				<2 RK_PB7 11 &pcfg_pull_up>;
		};
    };
};
```



#### 修改充电接口显示

kernel-6.1/drivers/usb/typec/tcpm/fusb302.c

kernel-6.1/drivers/usb/typec/tcpm/tcpm.c

```c

```



#### 修复WIFI热启动BUG

https://zhuanlan.zhihu.com/p/634180742 这个问题未能解决

gedit kernel-6.1/arch/arm64/boot/dts/rockchip/tspi-3m-rk3576-sdio-wifibt.dtsi

```
删除：
sdio_pwrseq: sdio-pwrseq {
    status = "okay";
    compatible = "mmc-pwrseq-simple";
    pinctrl-names = "default";
    pinctrl-0 = <&wifi_poweren_gpio>;
    post-power-on-delay-ms = <200>;
    reset-gpios = <&gpio1 RK_PC6 GPIO_ACTIVE_LOW>;
};

或者：
sdio_pwrseq: sdio-pwrseq {
    status = "disabled";
};
```

```
&sdio {
	status = "okay";
	max-frequency = <200000000>;
	no-sd;
	no-mmc;
	bus-width = <4>;
	disable-wp;
	cap-sd-highspeed;
	cap-sdio-irq;
	keep-power-in-suspend;
	mmc-pwrseq = <&sdio_pwrseq>;		# 删除此行
	non-removable;
	pinctrl-names = "default";
	pinctrl-0 = <&sdmmc1m0_bus4 &sdmmc1m0_clk &sdmmc1m0_cmd>;
	sd-uhs-sdr104;
};
```



### 2.添加驱动

#### 添加电池驱动

```bash
# 1.修改 Kconfig 配置
gedit kernel-6.1/drivers/power/supply/Kconfig
# 添加如下内容
config BATTERY_SW6208
    tristate "SW6208 power bank battery driver"
    depends on I2C && POWER_SUPPLY
    help
      Driver for ISmartWare SW6208 multi-port fast charge power bank chip.
      Reports battery capacity, voltage, charge status and chip temperature
      via the standard power_supply subsystem.


# 2.修改 Makefile 编译规则
gedit kernel-6.1/drivers/power/supply/Makefile
# 添加如下内容
obj-$(CONFIG_BATTERY_SW6208)    += sw6208_battery.o


# 3.创建驱动源码文件
gedit kernel-6.1/drivers/power/supply/sw6208_battery.c 
# 添加如下内容
```

```c
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/power_supply.h>
#include <linux/workqueue.h>

#define SW6208_REG_LAMP_STATUS 0x06
#define SW6208_REG_ADC_CTRL 0x12
#define SW6208_REG_ADC_DATA_H 0x13
#define SW6208_REG_ADC_DATA_L 0x14
#define SW6208_REG_FINAL_CAP 0x7E
#define SW6208_REG_CTRL 0x03
#define SW6208_CTRL_VALUE 0x0F

#define SW6208_ADC_CH_BAT_VOLT 0x00
#define SW6208_ADC_CH_IC_TEMP 0x02

#define SW6208_BIT_CHARGE_STS BIT(2)

/*
 * 根据你的电池容量修改这里
 *
 * 10000mAh电池:
 * 5000000uAh
 */
#define SW6208_DESIGN_CAPACITY_UAH 10000000

/* 轮询周期: 2s */
#define SW6208_POLL_INTERVAL (2 * HZ)

struct sw6208_battery {
  struct i2c_client *client;
  struct power_supply *psy;
  struct power_supply_desc desc;
  struct power_supply *usb_psy;
  struct power_supply_desc usb_desc;
  struct delayed_work work;
  int last_charging;
};

static enum power_supply_property sw6208_props[] = {
    POWER_SUPPLY_PROP_STATUS,      POWER_SUPPLY_PROP_PRESENT,
    POWER_SUPPLY_PROP_CAPACITY,    POWER_SUPPLY_PROP_VOLTAGE_NOW,
    POWER_SUPPLY_PROP_TEMP,        POWER_SUPPLY_PROP_CHARGE_COUNTER,
    POWER_SUPPLY_PROP_CHARGE_FULL, POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN,
    POWER_SUPPLY_PROP_MODEL_NAME,  POWER_SUPPLY_PROP_MANUFACTURER,
};

static enum power_supply_property sw6208_usb_props[] = {
    POWER_SUPPLY_PROP_ONLINE,
};

static int sw6208_usb_get_property(struct power_supply *psy,
                                   enum power_supply_property psp,
                                   union power_supply_propval *val) {
  struct sw6208_battery *bat = power_supply_get_drvdata(psy);
  int reg;

  switch (psp) {

  case POWER_SUPPLY_PROP_ONLINE:

    /*
     * 充电状态位置位说明有外部电源接入,
     * Android healthd 依赖此属性显示"充电中"图标
     */
    reg = i2c_smbus_read_byte_data(bat->client, SW6208_REG_LAMP_STATUS);

    if (reg < 0)
      return reg;

    val->intval = (reg & SW6208_BIT_CHARGE_STS) ? 1 : 0;

    break;

  default:

    return -EINVAL;
  }

  return 0;
}

static int sw6208_read_adc(struct sw6208_battery *bat, u8 ch, u16 *val) {
  int ret;
  int h, l;

  ret = i2c_smbus_write_byte_data(bat->client, SW6208_REG_ADC_CTRL, ch);

  if (ret < 0)
    return ret;

  usleep_range(1500, 2000);

  h = i2c_smbus_read_byte_data(bat->client, SW6208_REG_ADC_DATA_H);
  l = i2c_smbus_read_byte_data(bat->client, SW6208_REG_ADC_DATA_L);

  if (h < 0 || l < 0)
    return -EIO;

  *val = ((u16)h << 4) | (l & 0xf);
  return 0;
}

static int sw6208_get_capacity(struct sw6208_battery *bat) {
  int reg;

  reg = i2c_smbus_read_byte_data(bat->client, SW6208_REG_FINAL_CAP);

  if (reg < 0)
    return reg;

  return reg & 0x7f;
}

/*
 * 轮询充电状态, 变化时主动发送uevent通知Android框架
 *
 * 框架(healthd/BatteryService)只在收到power_supply_changed()
 * 的uevent后才会重新读取属性, 否则状态栏不会刷新
 */
static void sw6208_poll_work(struct work_struct *work) {
  struct sw6208_battery *bat =
      container_of(work, struct sw6208_battery, work.work);
  int charging;
  int reg;

  reg = i2c_smbus_read_byte_data(bat->client, SW6208_REG_LAMP_STATUS);

  if (reg >= 0) {
    charging = !!(reg & SW6208_BIT_CHARGE_STS);

    if (charging != bat->last_charging) {
      bat->last_charging = charging;

      power_supply_changed(bat->usb_psy);
      power_supply_changed(bat->psy);
    }
  }

  schedule_delayed_work(&bat->work, SW6208_POLL_INTERVAL);
}

static int sw6208_get_property(struct power_supply *psy,
                               enum power_supply_property psp,
                               union power_supply_propval *val) {

  struct sw6208_battery *bat = power_supply_get_drvdata(psy);

  int cap;
  u16 adc;
  int ret;
  int reg;

  switch (psp) {

  case POWER_SUPPLY_PROP_PRESENT:

    val->intval = 1;
    break;

  case POWER_SUPPLY_PROP_CAPACITY:

    cap = sw6208_get_capacity(bat);

    if (cap < 0)
      return cap;

    val->intval = cap;

    break;

  case POWER_SUPPLY_PROP_CHARGE_COUNTER:

    cap = sw6208_get_capacity(bat);

    if (cap < 0)
      return cap;

    /*
     * Android要求 uAh
     *
     * 容量百分比估算
     */
    val->intval = SW6208_DESIGN_CAPACITY_UAH * cap / 100;

    break;

  case POWER_SUPPLY_PROP_CHARGE_FULL:

    val->intval = SW6208_DESIGN_CAPACITY_UAH;

    break;

  case POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN:

    val->intval = SW6208_DESIGN_CAPACITY_UAH;

    break;

  case POWER_SUPPLY_PROP_VOLTAGE_NOW:

    ret = sw6208_read_adc(bat, SW6208_ADC_CH_BAT_VOLT, &adc);

    if (ret)
      return ret;

    /*
     * 输出 uV
     */
    val->intval = adc * 1200;

    break;

  case POWER_SUPPLY_PROP_STATUS:

    reg = i2c_smbus_read_byte_data(bat->client, SW6208_REG_LAMP_STATUS);

    if (reg < 0)
      return reg;

    if (reg & SW6208_BIT_CHARGE_STS) {
      /*
       * 充电中: 容量到100%则上报已充满
       */
      cap = sw6208_get_capacity(bat);

      if (cap < 0)
        return cap;

      val->intval = (cap >= 100) ? POWER_SUPPLY_STATUS_FULL
                                 : POWER_SUPPLY_STATUS_CHARGING;
    } else {
      val->intval = POWER_SUPPLY_STATUS_DISCHARGING;
    }

    break;

  case POWER_SUPPLY_PROP_TEMP:

    ret = sw6208_read_adc(bat, SW6208_ADC_CH_IC_TEMP, &adc);

    if (ret)
      return ret;

    /*
     * power_supply TEMP:
     * 0.1℃
     */
    val->intval = (adc * 100) / 682;

    break;

  case POWER_SUPPLY_PROP_MODEL_NAME:

    val->strval = "SW6208";

    break;

  case POWER_SUPPLY_PROP_MANUFACTURER:

    val->strval = "ismartware";

    break;

  default:

    return -EINVAL;
  }

  return 0;
}

static int sw6208_probe(struct i2c_client *client,
                        const struct i2c_device_id *id) {

  struct sw6208_battery *bat;
  struct power_supply_config cfg = {};
  int ret;
  int reg;

  bat = devm_kzalloc(&client->dev, sizeof(*bat), GFP_KERNEL);

  if (!bat)
    return -ENOMEM;

  bat->client = client;

  i2c_set_clientdata(client, bat);

  /* 初始化寄存器: i2cset -y 7 0x3c 0x03 0x0F b 短按键仅显示电量*/
  ret = i2c_smbus_write_byte_data(bat->client, SW6208_REG_CTRL,
                                  SW6208_CTRL_VALUE);

  if (ret < 0)
    dev_warn(&client->dev, "init ctrl reg failed: %d\n", ret);

  bat->desc.name = "sw6208-battery";

  bat->desc.type = POWER_SUPPLY_TYPE_BATTERY;

  bat->desc.properties = sw6208_props;

  bat->desc.num_properties = ARRAY_SIZE(sw6208_props);

  bat->desc.get_property = sw6208_get_property;

  cfg.drv_data = bat;

  bat->psy = devm_power_supply_register(&client->dev, &bat->desc, &cfg);

  if (IS_ERR(bat->psy))
    return PTR_ERR(bat->psy);

  /*
   * 注册USB电源psy, 供Android healthd识别充电器接入
   */
  bat->usb_desc.name = "sw6208-usb";

  bat->usb_desc.type = POWER_SUPPLY_TYPE_USB;

  bat->usb_desc.properties = sw6208_usb_props;

  bat->usb_desc.num_properties = ARRAY_SIZE(sw6208_usb_props);

  bat->usb_desc.get_property = sw6208_usb_get_property;

  bat->usb_psy =
      devm_power_supply_register(&client->dev, &bat->usb_desc, &cfg);

  if (IS_ERR(bat->usb_psy))
    return PTR_ERR(bat->usb_psy);

  /* 初始化充电状态缓存并启动轮询 */
  reg = i2c_smbus_read_byte_data(bat->client, SW6208_REG_LAMP_STATUS);
  bat->last_charging = (reg >= 0) ? !!(reg & SW6208_BIT_CHARGE_STS) : 0;

  INIT_DELAYED_WORK(&bat->work, sw6208_poll_work);
  schedule_delayed_work(&bat->work, SW6208_POLL_INTERVAL);

  dev_info(&client->dev, "SW6208 battery loaded\n");

  return 0;
}

static const struct of_device_id sw6208_of_match[] = {
    {
        .compatible = "ismartware,sw6208",
    },
    {}};

MODULE_DEVICE_TABLE(of, sw6208_of_match);

static const struct i2c_device_id sw6208_id[] = {{"sw6208", 0}, {}};

MODULE_DEVICE_TABLE(i2c, sw6208_id);

static struct i2c_driver sw6208_driver = {
    .driver =
        {
            .name = "sw6208-battery",
            .of_match_table = sw6208_of_match,
        },
    .probe = sw6208_probe,
    .id_table = sw6208_id,
};

module_i2c_driver(sw6208_driver);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SW6208 battery driver for Android");
```



### 3.添加到编译框架

方式1：Buildroot、Debian12、Ubuntu24、Android14通用，但是必须 lunch 选择配置文件后添加，并且重新 lunch 选择后会失效。

```bash
echo "CONFIG_BATTERY_SW6208=y" >> kernel-6.1/arch/arm64/configs/rk3576.config
cat kernel-6.1/arch/arm64/configs/rk3576.config

# 关掉rockchip自带的test_battery，实测发现如果不禁止会影响正常的电量显示。
gedit kernel-6.1/arch/arm64/configs/rockchip_defconfig

# 搜索 CONFIG_TEST_POWER=y 替换为如下配置:
# CONFIG_TEST_POWER is not set
```

方式2：Buildroot、Debian12和Ubuntu24可以单独添加一个配置文件，这样可以 lunch 选择自定义的配置文件，避免失效，Android14不支持。

```bash
# 复制一份配置文件
cp device/rockchip/.chips/rk3576/tspi_3m_rk3576_debian_bookworm_desktop_defconfig device/rockchip/.chips/rk3576/tspi_3m_rk3576_debian_bookworm_desktop_sw6208_08121d_defconfig
# 添加编译选项
echo "CONFIG_BATTERY_SW6208=y" >> device/rockchip/.chips/rk3576/tspi_3m_rk3576_debian_bookworm_desktop_sw6208_08121d_defconfig
# 重新选择编译文件
./build.sh lunch
4
```



### 4.重新编译

Buildroot、Debian12和Ubuntu24单独编译内核。

```bash
./build.sh kernel
# 得到boot.img，方便快速验证
ls -l kernel-6.1/boot.img 

# 验证成功后，重新全量编译
./build.sh all

# 最终完成目录
ls -l rockdev
```

Android14单独编译内核失败，只能全量重新编译。

```bash
# 设置环境变量
source build/envsetup.sh

# 选择配置文件。每次编译必须
lunch tspi_3m-userdebug		# 有root、有串口输入
lunch tspi_3m-user

# 一键开始编译全部
./build.sh -UKAup -J$(nproc)
# 只重新编译内核并生成镜像，适合编译过一次的情况
./build.sh -K -J$(nproc)

# 最终linux完成目录
ls -l rockdev/Image-tspi_3m/update.img
nautilus rockdev/Image-tspi_3m/
```



### 5.烧录与验证

验证驱动是否生效，烧录完成重启后，执行以下命令验证：

#### 验证电池功能

```bash
# 获取电池电量百分比，I2C直取
i2cget -y 7 0x3c 0x7e

# 短按键仅显示电量
i2cget -y 7 0x3c 0x03
i2cset -y 7 0x3c 0x03 0x0F b

# 短按键仅显示电量
i2cset -y 7 0x3c 0x03 0x0F b

# 触发 A1 口设备插入事件
i2cget -y 7 0x3c 0x19
i2cset -y 7 0x3c 0x19 0x01 b

dmesg | grep sw6208

# 查看设备节点是否生成
ls /sys/class/power_supply/sw6208-battery/

# 读取电量
cat /sys/class/power_supply/sw6208-battery/capacity

# 读取电池电压（单位微伏）
cat /sys/class/power_supply/sw6208-battery/voltage_now

# 读取充放电状态
cat /sys/class/power_supply/sw6208-battery/status

cat /sys/class/power_supply/sw6208-battery/temp+

# 如果驱动已经运行
su
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/unbind
i2cget -y 7 0x3c 0x72
i2cget -y 7 0x3c 0x7E
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/bind

su
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/unbind
i2cset -y 7 0x3c 0x31 0x0C b
i2cset -y 7 0x3c 0x04 0x01 b
i2cset -y 7 0x3c 0x19 0x01 b
i2cget -y 7 0x3c 0x08
i2cget -y 7 0x3c 0x0C
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/bind

su
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/unbind
i2cset -y 7 0x3c 0x04 0x01 b
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/bind

su
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/unbind
i2cset -y 7 0x3c 0x31 0x08 b
i2cget -y 7 0x3c 0x31
i2cset -y 7 0x3c 0x19 0x01 b
i2cget -y 7 0x3c 0x19
echo 7-003c > /sys/bus/i2c/drivers/sw6208-battery/bind
```





