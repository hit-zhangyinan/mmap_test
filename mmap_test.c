#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

// 获取页大小，通常为 4096 字节
#define PAGE_SIZE sysconf(_SC_PAGESIZE)

// 将虚拟地址 addr 转换为物理地址
unsigned long get_physical_address(unsigned long virt_addr) {
    int fd;
    unsigned long pfn; // 物理页帧号
    off_t offset;

    // 打开 pagemap 文件
    fd = open("/proc/self/pagemap", O_RDONLY);
    if (fd == -1) {
        perror("open pagemap");
        return 0;
    }

    // 计算 pagemap 文件中的偏移量
    offset = (virt_addr / PAGE_SIZE) * 8;

    // 定位到对应的条目
    if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
        perror("lseek pagemap");
        close(fd);
        return 0;
    }

    // 读取 8 字节的条目
    if (read(fd, &pfn, 8) != 8) {
        perror("read pagemap");
        close(fd);
        return 0;
    }

    close(fd);

    // 如果页不在内存中，则返回 0
    if (!(pfn & (1ULL << 63))) {
        fprintf(stderr, "Page not present in memory.\n");
        return 0;
    }

    // 提取 PFN，并计算物理地址
    pfn &= 0x7FFFFFFFFFFFFF;
    printf("pfn = 0x%lx\n", pfn);
    return (pfn * PAGE_SIZE) + (virt_addr % PAGE_SIZE);
}

int main() {
    // 分配 1MB 内存
    char *p = malloc(1024 * 1024);
    if (p == NULL) {
        perror("malloc");
        return 1;
    }

    printf("Virtual address of p: %p\n", (void*)p);

    // 访问内存以触发物理页分配
    const char* str = "hello world\n";
    memcpy(p, str, strlen(str) + 1);

    // 获取第一个字节的物理地址
    unsigned long physical_addr = get_physical_address((unsigned long)p);
    if (physical_addr) {
        printf("Physical address of p[0]: 0x%lx\n", physical_addr);
    }

    for ( ; ; ) {
        sleep(2);
    }

    free(p);
    return 0;
}
