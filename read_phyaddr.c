#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/moduleparam.h>
#include <asm/page.h>

// 假设这是你从其他地方获得的物理地址
static unsigned long phys_addr = 0;
module_param(phys_addr, ulong, 0);
MODULE_PARM_DESC(phys_addr, "The physical address to access.");

static int __init my_module_init(void) {
    void *virt_addr;
    unsigned long pfn;
    if (phys_addr == 0) {
        printk(KERN_ERR "No physical address provided. Use 'phys_addr=<address>' when loading.\n");
        return -EINVAL;
    }

    pfn = __phys_to_pfn(phys_addr);
    if (pfn_valid(pfn)) {
        // 物理地址位于可直接映射的 RAM 范围内
        // 这意味着它通常可以通过 __va() 宏转换为内核虚拟地址
        virt_addr = __va(phys_addr);

        printk(KERN_INFO "Physical address 0x%lx maps to kernel virtual address 0x%lx\n",
            phys_addr, (unsigned long)virt_addr);

        // 现在你可以通过 virt_addr 来访问物理内存了
        // 假设这是一个 char 数组
        char *p = (char *)virt_addr;
        printk(KERN_INFO "Read data from kernel virtual address 0x%lx: %s\n", (unsigned long)virt_addr, p);
    }
    else {
        pr_err("pfn invalid! Cannot map Physical address 0x%lx to kernel virtual address\n", phys_addr);
    }

    return 0;
}

static void __exit my_module_exit(void) {
    printk(KERN_INFO "Module exited.\n");
}

module_init(my_module_init);
module_exit(my_module_exit);
MODULE_LICENSE("GPL");
