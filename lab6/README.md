# Лабораторна робота № 6 ІО-46 Попович Мілана
## Тема:
Розробка модулів ядра операційної системи. Linux Kernel 2 (Debugging)

## Завдання: 
Ознайомлення з механізмами аварійної зупинки ядра Linux (`BUG_ON`, `Kernel Oops`), збіркою модуля з налагоджувальною інформацією (`-g`) та локалізацією помилок за допомогою `objdump` і `gdb`. 

## Розділи: 
[Підготовка до завдання (адреси завантаження модулів на sysfs)](#підготовка-до-завдання) \
[Виконання завдання 1](#виконання-завдання-1)

## Хід роботи

### Підготовка до завдання
1. Перегляд адрес завантаження модулів на sysfs у каталозі поруч з параметрами модуля: `/sys/module/<modulename>/sections/`

<img src="https://github.com/MilanaPopovych/AK-2_Labwork/blob/4812d8c9e74ed96ebbec9db42c22277722a6dbbc/lab6/img/Screenshot%20From%202026-12-06%2002-10-17.png" 
	width="500">

Примітка: Файли з адресами мають такі ж назви, як було названо секції, тобто починаються з крапки (.text, .init.text, ...).

### Виконання завдання 1

#### 1. Використання макросу BUG_ON() для перевірки вхідного параметра

Замість повернення коду помилки при перевірці граничного значення параметра `howmany > 10` та виведення повідомлення printk(KERN_ERR) додано макрос `BUG_ON(howmany > 10);` у функцію ініціалізації hello_init():

```c
static int __init hello_init(void) 
{
    uint i;
    struct hello_time_node *ptr;
    /*BUG_ON() замість повідомлення, повертаємо -EINVAL */
	BUG_ON(howmany > 10);
    /* ... */
}
```

#### 2. Імітація помилки `kmalloc() == NULL`

У циклі виділення пам'яті під елементи двозв'язного списку `hello_list_head` додано штучно обнулення вказівника ptr на 5-й ітерації циклу без подальшої перевірки коректності виділення пам'яті перед використанням: 

```c
	/* Вивід Hello, world! відповідно до значення howmany */
	for (i=0; i < howmany; i++) {
		ptr = kmalloc(sizeof(*ptr), GFP_KERNEL);
		/* Імітація помилки kmalloc() == 0 для 5-го ел-та */
		if (i == 4) ptr = NULL;
        /* Заносимо поточний час ядра у відповідне поле */
		ptr->time = ktime_get(); 
		list_add_tail(&ptr->list, &hello_list_head);
		printk(KERN_INFO "Hello, world!\n");
		/* ... */
		}
	return 0;
```

При запуску модуля зі значенням howmany >=5 перші чотири елементи успішно виділяються в пам'яті та додаються до списку. На п'ятій ітерації, вказівник ptr набуває значення `0x00000000`, після чого виконується звернення до поля структури `ptr->time = ktime_get();`.
Оскільки поле time розташоване зі зміщенням +8 байтів від початку структури `struct hello_time_node`, процесор намагається виконати запис за віртуальною адресою **0x00000008**, що призводить до аварії **Unable to handle kernel NULL pointer dereference at virtual address 00000008 when write**. 

<img src="https://github.com/MilanaPopovych/AK-2_Labwork/blob/4812d8c9e74ed96ebbec9db42c22277722a6dbbc/lab6/img/Screenshot%20From%202026-12-07%2002-39-18.png" 
	width="600">

#### 3. Зміни конфігурації збірки (Kbuild та Makefile)

До файлу Kbuild додано прапорець компілятора `ccflags-y += -g`: 

```c
# kbuild part of makefile
obj-m := hello.o
ccflags-y += -g
```

Під час збірки система Kbuild створює модуль ядра Linux, у якому збережено таблицю символів і метадані для налагодження (налагоджувальну інформацію в форматі DWARF) -- hello.ko.unstripped. \
Makefile пакує зібраний модуль hello.ko в образ кореневої файлової системи для завантаження в емуляторі за допомогою цілі install: 

```c
install: default
	echo "hello.ko" | cpio -o -H newc | gzip -9 > /tmp/mod.cpio.gz
	cat ~/repos/busybox/base_rootfs.cpio.gz /tmp/mod.cpio.gz > ~/repos/busybox/rootfs.cpio.gz
```
Залежність від default гарантує попередню компіляцію модуля, а подальші команди формують готовий до запуску образ кореневої файлової системи з доданим до неї файлом модуля `hello.ko`. Такий підхід дозволяє уникнути повторної перезбірки образу BusyBox після кожної зміни в коді модуля.

<img src="https://github.com/MilanaPopovych/AK-2_Labwork/blob/4812d8c9e74ed96ebbec9db42c22277722a6dbbc/lab6/img/Screenshot%20From%202026-12-06%2013-54-42.png"
	width="600">

#### 4. Отримання повідомлень Kernel Oops та локалізація місць аварій

1. Тестування BUG_ON (insmod hello.ko howmany=11):

<img src="https://github.com/MilanaPopovych/AK-2_Labwork/blob/4812d8c9e74ed96ebbec9db42c22277722a6dbbc/lab6/img/Screenshot%20From%202026-12-06%2015-16-23.png" 
	width="700"> 

Аналіз результатів тестування: під час спроби завантажити модуль командою `insmod hello.ko howmany=11` ядро зафіксувало аварію `kernel BUG at hello.c:33!` зі зміщенням вказівника команд `PC is at hello_init+0x18/0xf80 [hello]` та кодом інструкції (`e7f001f2`).

<img src="https://github.com/MilanaPopovych/AK-2_Labwork/blob/4812d8c9e74ed96ebbec9db42c22277722a6dbbc/lab6/img/Screenshot%20From%202026-12-06%2015-16-52.png" 
	width="700">

Цей код є спеціальною невизначеною інструкцією архітектури ARM, згенерованої макросом BUG_ON() при виконанні умови помилки. Виконання інструкції викликає виняток ядра рівня `Internal error: Oops - BUG: 0`, внаслідок чого ядро примусово завершує поточний процес простору користувача сигналом SIGSEGV -- Segmentation fault. При цьому модуль залишається в стані `hello(O+)` (неініціалізований/пошкоджений), що унеможливлює його подальше вивантаження (rmmod) без перезавантаження системи.

<img src="https://github.com/MilanaPopovych/AK-2_Labwork/blob/4812d8c9e74ed96ebbec9db42c22277722a6dbbc/lab6/img/Screenshot%20From%202026-12-06%2015-17-21.png" 
	width="700">

2. Тестування NULL pointer dereference (insmod hello.ko howmany=5):

<img src="https://github.com/MilanaPopovych/AK-2_Labwork/blob/4812d8c9e74ed96ebbec9db42c22277722a6dbbc/lab6/img/Screenshot%20From%202026-12-07%2002-39-18.png" 
	width="600"> 

Аналіз результатів тестування: після виведення повідомлень "Hello, world!" ядро зафіксувало зі зміщенням `PC is at hello_init+0x7c/0xf80 [hello]`, нульовим значенням в базовому регістрі `r5 = 00000000` та опкодом (`e1c500f8`). 

3. Пошук місця аварії за hello.ko.unstripped:

За вимогами завдання, виконаємо локалізацію місця аварії за допомогою наступних утиліт:

* `objdump`

<img src=""
	width="600">

Аналіз результатів виконання команди:

* `gdb` (`gdb-multiarch`)

<img src=""
	width="600">

Аналіз результатів виконання команди:

### Висновок 

В ході лабораторної роботи було розроблено ... /
У середовищі QEMU протестовано два аварійні сценарії, що генерують повідомлення Kernel Oops. За допомогою утиліти дизасемблювання arm-linux-gnueabihf-objdump -dS та налагоджувача gdb-multiarch за зміщеннями з логів Kernel Oops успішно локалізовано точні рядки вихідного коду та машинні інструкції обох аварій (BUG_ON(howmany > 10); у рядку 33 та ptr->time = ktime_get(); у рядку 44). Отримані результати наочно підтвердили ефективність аналізу дампу регістрів, зміщення вказівника команд PC та налагоджувальних символів для пошуку помилок у модулях ядра Linux.
