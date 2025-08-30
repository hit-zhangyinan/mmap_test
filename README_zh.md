# 以 read_phyaddr 为例演示在 Fedora 42 上如何安装 ko

## 设置 DKMS

```bash
sudo dnf install dkms openssl
sudo dkms generate_mok

# we need this defined password later
MOK_PASSWD="fedora"

sudo mokutil -i /var/lib/dkms/mok.pub << EOI
${MOK_PASSWD}
${MOK_PASSWD}
EOI

# use this command to enter "UEFI key management"
sudo systemctl reboot
```

在重启后的蓝色界面按任意键进入 MOK 管理，见图 1

![图 1](https://github.com/dell/dkms/blob/main/images/mok-key-1.png)

选择 "Enroll MOK"，选择 "Continue"，选择 "Yes"，在输入密码界面输入 fedora，然后重启

## 编写 dkms.conf 文件并构建 ko

仿照我的配置文件，把 BUILT_MODULE_NAME 和 PACKAGE_NAME 更改为自己的 ko 名字

DEST_MODULE_LOCATION 指定 ko 的压缩文件存放在哪个路径

/kernel 代表 /lib/modules/6.14.6-300.fc42.x86_64/kernel

/updates 代表 /lib/modules/6.14.6-300.fc42.x86_64/updates

/extra 代表 /lib/modules/6.14.6-300.fc42.x86_64/extra

在编写完成后，在 /usr/src 下新建一个文件夹，文件夹名字必须是 `PACKAGE_NAME-PACKAGE_VERSION`

例如 `sudo mkdir /usr/src/read_phyaddr-1.0`

然后把构建 ko 需要的源代码和 Makefile 复制到 /usr/src/read_phyaddr-1.0 中

```bash
$ ls
dkms.conf  Makefile  README.md  read_phyaddr.c  mmap_test.c

$ sudo cp -r . /usr/src/read_phyaddr-1.0
$ cd /usr/src/read_phyaddr-1.0
```

在 /usr/src/read_phyaddr-1.0 路径下 build：

```bash
$ sudo dkms build -m read_phyaddr -v 1.0
Deprecated feature: CLEAN (/usr/src/read_phyaddr-1.0/dkms.conf)
Creating symlink /var/lib/dkms/read_phyaddr/1.0/source -> /usr/src/read_phyaddr-1.0

Sign command: /lib/modules/6.14.6-300.fc42.x86_64/build/scripts/sign-file
Signing key: /var/lib/dkms/mok.key
Public certificate (MOK): /var/lib/dkms/mok.pub

Building module(s)... done.
Signing module /var/lib/dkms/read_phyaddr/1.0/build/./read_phyaddr.ko

$ sudo dkms install -m read_phyaddr -v 1.0
Deprecated feature: CLEAN (/var/lib/dkms/read_phyaddr/1.0/source/dkms.conf)
Installing /lib/modules/6.14.6-300.fc42.x86_64/extra/read_phyaddr.ko.xz
Running depmod..... done.
```

## 安装 ko

```bash
$ cd /lib/modules/6.14.6-300.fc42.x86_64/extra/

# under /lib/modules/6.14.6-300.fc42.x86_64/extra/
$ sudo xz -d read_phyaddr.ko.xz
$ sudo insmod read_phyaddr.ko phys_addr=<...>
$ sudo dmesg | tail -10
```

## test result

### run user program

```txt
sudo ./mmap_test
Virtual address of p: 0x7f665f9b2010
pfn = 0x154ce7
Physical address of p[0]: 0x154ce7010

```

### insmod ko with parameter

```txt
sudo dmesg
[14695.177814] Physical address 0x154ce7010 maps to kernel virtual address 0xffff8ac9d4ce7010
[14695.177822] Read data from kernel virtual address 0xffff8ac9d4ce7010: hello world

```

## 注意事项

需要以 sudo 运行 mmap_test，否则没有权限读取 pagemap
