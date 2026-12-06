// SPDX-License-Identifier: Dual BSD/GPL
#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/moduleparam.h>
#include <linux/list.h>
#include <linux/ktime.h>
#include <linux/slab.h>
#include <linux/bug.h>

MODULE_AUTHOR("Serhii Popovych <serhii.popovych@globallogic.com>");
MODULE_DESCRIPTION("Hello, world in Linux Kernel Training");
MODULE_LICENSE("Dual BSD/GPL");

struct hello_time_node {
	struct list_head list;
	ktime_t time;
};

/* Статична змінна голови списку  */
static LIST_HEAD(hello_list_head);

static uint howmany = 1;
module_param(howmany, uint, S_IRUGO);
/* Опис параметра */
MODULE_PARM_DESC(howmany, "Кількість виведень повідомлення Hello, world!");

static int __init hello_init(void)
{
	uint i;
	struct hello_time_node *ptr; 
	/*BUG_ON() замість повідомлення, повертаємо -EINVAL */
	BUG_ON(howmany > 10);
	/* Якщо знач. 0 або між 5 і 10 -- попередження і вивід */
	if (howmany == 0 || (howmany >= 5 && howmany <= 10)) {
		printk(KERN_WARNING "Параметр howmany дорівнює %u\n", howmany);
	}
	/* Вивід Hello, world! відповідно до значення howmany */
	for (i=0; i < howmany; i++) {
		ptr = kmalloc(sizeof(*ptr), GFP_KERNEL);
		/* Імітація помилки kmalloc() == 0 для 5-го ел-та */
		if (i == 4) ptr = NULL;
		/* Заносимо поточний час ядра у відповідне поле */
		ptr->time = ktime_get(); 
		list_add_tail(&ptr->list, &hello_list_head);
		printk(KERN_INFO "Hello, world!\n");
	}
	return 0;
}

static void __exit hello_exit(void){
	/* Вказівники для поточного ел-та та тимчасового */
	struct hello_time_node *md, *tmp;
	/* Прохід по списку з безпечним вилученням ел-тів */
	list_for_each_entry_safe(md, tmp, &hello_list_head, list) {
		/* Час події в наносек. */
		printk(KERN_INFO "Час події: %lld ns\n", ktime_to_ns(md->time));
		/* Вилучення ел-та зі списку */
		list_del(&md->list);
		/* Звільнення пам'яті */
		kfree(md);
	}
	printk(KERN_INFO "Goodbye, world!\n");
}

module_init(hello_init);
module_exit(hello_exit);
