# Sony ILCE-7M3 的 glibc 2.44 移植分支

本分支从 `2.11.2-08020703` 分出，合入 GNU `glibc-2.44`
（`c3a3a9808ad3ab4a3336836833f83288b672ccbf`）。合并提交使用上游完整源码树，
后续提交单独移植 Sony 的 ARM 接口。新版已经包含 ARM 移植代码，不需要再添加
`glibc-ports-2.11`。原有 133 个补丁没有逐个重放，也没有验证所有旧行为。

## 运行环境限制

**请勿直接替换原厂相机中的 libc 或动态加载器。**
Sony 公布的 [4.02](https://oss.sony.net/Products/Linux/DI/ILCE-7M3_Ver402.html)
和 [4.04](https://oss.sony.net/Products/Linux/DI/ILCE-7M3_Ver404.html)
内核源码中，`linux/Makefile` 的版本为 3.0.27。
本分支的 ARM 构建最低要求 Linux 3.2.0，未移植旧版放宽内核版本检查的补丁。
即使能启动，也无法由此推断旧内核具备所需的系统调用。
构建需要 GCC 12.1 或更高版本，原厂 GCC 4.5.1 不适用。

## Sony 相对超时接口

在 32 位 ARM Linux 上保留 `pthread_cond_timedwait_reltime_np`。
旧 ARM EABI 的符号版本为 `GLIBC_2.4`。新版的实现位于 libc 中，
使用单调时钟计算截止时间并交由 NPTL 等待。64 位时间模式通过
`__pthread_cond_timedwait_reltime_np64` 访问。负时间和非法纳秒值返回
`EINVAL`，截止时间溢出返回 `EOVERFLOW`。不保证与旧实现的全部边界行为一致。

## 交叉编译和验证

在源码根目录执行。以下示例使用 Debian ARM EABI 交叉工具链、GNU Make、
GNU Awk、Bison、Python 3、QEMU user 和标准宿主构建工具。其他依赖参见
[INSTALL](../INSTALL)。构建和安装目录均位于源码树外。

```sh
src=$PWD
work=$(mktemp -d)
mkdir "$work/build"
cd "$work/build"
CC='arm-linux-gnueabi-gcc-12 -march=armv7-a -mfloat-abi=softfp -mfpu=vfpv3-d16' \
CXX=false "$src/configure" --prefix=/usr --host=arm-linux-gnueabi \
  --build="$(gcc -dumpmachine)" --with-headers=/usr/arm-linux-gnueabi/include \
  --disable-werror
make -j6
make -j6 check-abi
make install install_root="$work/stage"
"$src/sony/check-arm.sh" "$work/stage"
```

测试覆盖 32 位和 64 位时间模式下的错误参数、超时和跨线程唤醒。
QEMU 用户态测试使用宿主内核，无法验证相机内核或原厂应用兼容性。
