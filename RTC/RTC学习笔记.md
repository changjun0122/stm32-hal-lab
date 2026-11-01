# STM32F103 RTC 学习笔记

> 对应工程：`D:\stm32\HAL\RTC`（CubeMX + HAL 库，芯片 STM32F103C8T6）  
> 这份笔记结合工程里实际写的代码（`kk_rtc.c` / `kk_rtc.h` / `rtc.c` / `main.c`）来讲解。

---

## 1. RTC 是什么，长什么样

RTC（Real-Time Clock，实时时钟）是芯片内部一个**独立供电、带日历功能的低功耗外设**，用来在系统断电后继续走时间。

逻辑结构：

```
32.768kHz 晶振(LSE)  →  预分频器(÷32768)  →  计数器/日历寄存器
                                              ├── 闹钟 A/B
                                              └── 唤醒 / 入侵检测
```

物理上在板子上看到的就是三样东西：

- 一颗 **32.768 kHz 晶振**（接 PC14/PC15），旁边两颗负载电容；
- 一个 **VBAT 引脚** 外接的纽扣电池（3V，如 CR2032），主电源掉电后由它续命；
- 芯片内部一小块数字逻辑（计数器 + 日历寄存器）。

关键点：F1 系列的 RTC 是个**纯 32 位计数器**，内部存的是"从起点到现在的秒数"（Unix 时间戳），**没有硬件日历**——年月日时分秒的换算靠软件（本工程用 C 标准库 `mktime` / `gmtime` 完成）。这点和 F4/F7/H7 不同（后者有真正的 BCD 日历寄存器）。

---

## 2. CubeMX 配置（本工程已做的）

从 `RTC.ioc` 里能看到的关键配置：

| 项         | 配置                                     |
| --------- | -------------------------------------- |
| 时钟源       | `RCC_RTCCLKSOURCE_LSE`（外部低速晶振 32768Hz） |
| RTC 频率    | 32768                                  |
| PC14/PC15 | `LSE-External-Oscillator`              |
| 使能        | `RTC_Enabled`                          |

### 关于 `AsynchPrediv = RTC_AUTO_1_SECOND`（重要，别理解错）

先澄清一个常见误解：**`RTC_AUTO_1_SECOND` 在 F1 上不是"无效字段"，它是有效的，而且必须这么写。**

在 `stm32f1xx_hal_rtc.h` 里它的值是：

```c
#define RTC_AUTO_1_SECOND  0xFFFFFFFFU   // 特殊哨兵值，不是分频数
```

`HAL_RTC_Init()` 看到这个哨兵值时，会走"自动算 1 秒时基"的分支：

```c
if (hrtc->Init.AsynchPrediv != RTC_AUTO_1_SECOND)
{
    prescaler = hrtc->Init.AsynchPrediv;          // 用户直接给分频数
}
else
{
    prescaler = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_RTC);  // 拿到 LSE = 32768
    prescaler = prescaler - 1U;                    // 32768 - 1 = 32767
}
/* 写入 RTC_PRLH / RTC_PRLL */
WRITE_REG(hrtc->Instance->PRLH, ((prescaler >> 16U) & RTC_PRLH_PRL));
WRITE_REG(hrtc->Instance->PRLL, (prescaler & RTC_PRLL_PRL));
```

所以 `PRL = 32767`，LSE 32768Hz ÷ (32767+1) = **1 Hz**，正好一秒一跳。这是 F1 上最标准、最推荐的写法。

> 顺带一提：`HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_RTC)` 返回 32768 的前提是 **`SystemClock_Config()` 里已经配好 LSE 并使能**（`RCC_RTCCLKSOURCE_LSE` + `LSEState = RCC_LSE_ON`），本工程满足，所以没问题。

### 那 `MX_RTC_Init()` 里为什么要提前 return？

**不是为了"绕开默认初始化流程"**，真实原因是：

要在调用 `HAL_RTC_Init()` **之前**先读备份寄存器，判断这次是"首次上电"还是"复位后重启"。只有首次上电才需要设置初始时间，否则会把用户已经走准的时间冲掉。

所以 `MX_RTC_Init()` 的 USER CODE 段里先填好 `hrtc` 的两个 Init 字段，然后直接把活交给 `KK_RTC_Init()`，再 `return` 掉后面 CubeMX 生成的默认代码。

**但这里有坑，见下面第 4 节第 1 条。**

---

## 3. 代码分层

工程把 RTC 封装成了三个函数（`kk_rtc.h`）：

```c
void              KK_RTC_Init();                 // 初始化（只做一次）
HAL_StatusTypeDef KK_RTC_SetTime(struct tm* t);  // 设置时间
struct tm*        KK_RTC_GetTime();              // 读取时间
```

### 3.1 初始化 `KK_RTC_Init()`

核心思想：**用备份寄存器做"已初始化"标记**，避免每次上电都重置时间。

```c
#define RTC_INIT_FLAG 0x2333

void KK_RTC_Init()
{
    // 1. 读备份寄存器，如果已经写过标记，说明 RTC 之前初始化过，直接返回
    uint32_t initFlag = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1);
    if(initFlag == RTC_INIT_FLAG) return;

    // 2. 第一次上电：真正初始化 RTC
    if (HAL_RTC_Init(&hrtc) != HAL_OK)
        Error_Handler();

    // 3. 设一个初始时间
    struct tm time = {
        .tm_year = 2026 - 1900,   // struct tm 里年份是"从 1900 起算"
        .tm_mon  = 10 - 1,        // 月份是 0~11，所以要减 1
        .tm_mday = 20,
        .tm_hour = 23,
        .tm_min  = 59,
        .tm_sec  = 59,
    };
    KK_RTC_SetTime(&time);

    // 4. 写标记，下次上电就不会再重置时间了
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, RTC_INIT_FLAG);
}
```

要点：

- **备份寄存器（BKP_DRx）** 和 RTC 一样，靠 VBAT 电池供电，主电源断电后数据仍在。所以拿它当"是否初始化过"的持久标记最合适。
- `struct tm` 的两个坑：`tm_year` 要 `-1900`，`tm_mon` 要 `-1`。

### 3.2 设置时间 `KK_RTC_SetTime()`

F1 的 RTC 存的是 Unix 时间戳，所以设置时间 = 把 `struct tm` 转成秒数，写进计数器。

```c
HAL_StatusTypeDef KK_RTC_SetTime(struct tm* time)
{
    uint32_t unixTime = mktime(time);   // 本地时间 → Unix 秒数
    return RTC_WriteTimeCounter(&hrtc, unixTime);
}
```

`RTC_WriteTimeCounter` 内部（工程从标准库抄过来精简的）做了三件事：

1. `RTC_EnterInitMode` —— 等 `CRL` 的 `RTOFF` 置位，再关写保护；
2. 把 32 位秒数拆成高 16 位写 `CNTH`、低 16 位写 `CNTL`；
3. `RTC_ExitInitMode` —— 重新开写保护。

### 3.3 读取时间 `KK_RTC_GetTime()`

```c
struct tm* KK_RTC_GetTime()
{
    time_t unixTime = RTC_ReadTimeCounter(&hrtc);  // 读计数器 → 秒数
    return gmtime(&unixTime);                       // 秒数 → UTC 时间
}
```

`RTC_ReadTimeCounter` 的细节：F1 的计数器是 16 位分两个寄存器存（`CNTH` 高 16 位、`CNTL` 低 16 位），读的时候**要读两次 CNTH 防止进位翻车**——如果两次读到的 `CNTH` 不一致，说明中间发生了进位，就重读 `CNTL` 再拼一次。

### 3.4 主循环里打印时间

```c
struct tm *now;
while (1)
{
    now = KK_RTC_GetTime();
    sprintf(message, "%d-%d-%d %02d:%02d:%02d:",
            now->tm_year + 1900,   // 记得 +1900
            now->tm_mon + 1,       // 记得 +1
            now->tm_mday,
            now->tm_hour, now->tm_min, now->tm_sec);
    HAL_UART_Transmit(&huart2, (uint8_t *)message, strlen(message), HAL_MAX_DELAY);
    HAL_Delay(1000);
}
```

---

## 4. 容易踩的坑

### 4.1 【严重】备份标记在"时钟未使能"时读不到，导致每次复位都重置时间

这是本工程当前**真实存在**的问题，务必看。

`HAL_RTCEx_BKUPRead()` 的实现是裸地址访问，**它自己不会使能任何时钟**：

```c
uint32_t HAL_RTCEx_BKUPRead(RTC_HandleTypeDef *hrtc, uint32_t BackupRegister)
{
  backupregister = (uint32_t)BKP_BASE;
  backupregister += (BackupRegister * 4U);
  pvalue = (*(__IO uint32_t *)(backupregister)) & BKP_DR1_D;   // 直接读内存地址
  return pvalue;
}
```

而真正使能 `BKP` 时钟、`RTC` 时钟、打开备份域写访问的代码，全部在 `HAL_RTC_MspInit()` 里：

```c
void HAL_RTC_MspInit(RTC_HandleTypeDef* rtcHandle)
{
  if(rtcHandle->Instance==RTC)
  {
    HAL_PWR_EnableBkUpAccess();      // 打开备份域访问（DBP）
    __HAL_RCC_BKP_CLK_ENABLE();      // BKP 时钟
    __HAL_RCC_RTC_ENABLE();          // RTC 时钟
  }
}
```

而 `HAL_RTC_MspInit()` **只被 `HAL_RTC_Init()` 调用**，且只在 `hrtc.State == HAL_RTC_STATE_RESET` 时调用：

```c
HAL_StatusTypeDef HAL_RTC_Init(RTC_HandleTypeDef *hrtc)
{
  ...
  if (hrtc->State == HAL_RTC_STATE_RESET)
  {
    hrtc->Lock = HAL_UNLOCKED;
    HAL_RTC_MspInit(hrtc);      // ← 只有这里会开时钟
  }
  ...
}
```

**于是形成死循环：**

```
KK_RTC_Init()
  └─ 读 BKP_DR1（此时 BKP 时钟还没开 → 读到 0）
      └─ 0 != 0x2333 → 判定"未初始化"
          └─ 调 HAL_RTC_Init() → MspInit() → 这时才开时钟
              └─ 设置时间为 2026-10-20 23:59:59，写标记 0x2333
```

下一次复位/重新上电时，APB1 的 `BKPEN` 被复位清零 → 又是"时钟没开就读" → 又读到 0 → **又把时间重置成 2026-10-20 23:59:59**。

**结果：备份寄存器标记形同虚设，时间在每次复位后都会倒回初始值。**

（只有在"不复位、只掉主电"的场景下才可能碰巧正确，因为那时 `BKPEN` 仍保持，取决于具体复位源。）

### 修正方法

**先初始化（让时钟/备份域就绪），再读标记判断是否需要设时间。** 把 `KK_RTC_Init()` 改成：

```c
void KK_RTC_Init(void)
{
    /* 1. 先真正初始化 RTC：这一步会把 BKP/RTC 时钟和备份域访问都打开 */
    if (HAL_RTC_Init(&hrtc) != HAL_OK)
        Error_Handler();

    /* 2. 时钟已就绪，现在读备份寄存器才是可信的 */
    if (HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1) == RTC_INIT_FLAG)
        return;   /* 已经初始化过，保留原来的走时，不覆盖 */

    /* 3. 首次上电：设置初始时间 + 打标记 */
    struct tm time = {
        .tm_year = 2026 - 1900,
        .tm_mon  = 10 - 1,
        .tm_mday = 20,
        .tm_hour = 23,
        .tm_min  = 59,
        .tm_sec  = 59,
    };
    KK_RTC_SetTime(&time);
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, RTC_INIT_FLAG);
}
```

放心：`HAL_RTC_Init()` 内部只是重配 `PRLH/PRLL`（分频器）和 `CRL` 的输出位，**不会清 `CNTH/CNTL` 计数器**，所以反复调用不会丢时间。

### 4.2 其他坑

1. **`tm_year` / `tm_mon` 偏移**：`struct tm` 年份从 1900 起算、月份 0~11。写错会导致日期差几年/差一个月。
2. **`mktime` 用的是本地时区，`gmtime` 用 UTC**：本工程设时间用 `mktime`（本地时区），读时间用 `gmtime`（UTC），两者若时区不一致会差 8 小时（中国 UTC+8）。要严格一致，建议**设和读都用 `mktime` + `localtime`，或都用 `gmtime` 一套**。
3. **备份寄存器标记本身**：只在 VBAT 有电时有效。纽扣电池没接/没电时 `BKP_DR1` 会丢，那时确实需要重新对时，属于正常现象。
4. **`BKP_DR1` 只有低 16 位有效**：`HAL_RTCEx_BKUPRead` 里做了 `& BKP_DR1_D`（`0xFFFF`），所以标记值不要超过 0xFFFF。`0x2333` 没问题。
5. **`KK_RTC_GetTime()` 返回 `gmtime` 的静态缓冲区指针**：多次调用会互相覆盖，单线程没事，但别把这个指针存下来长期用。
6. **`MX_RTC_Init()` 里 `return` 会让后面代码变成死代码**：功能上没害（活已经干完了），但编译器可能报 unreachable code 警告，而且 CubeMX 重新生成时这整段默认初始化都不会生效——**以后想用默认流程必须手动删掉 `return`**。
7. **`hrtc.Init.OutputRemap` 未赋值**：F1 的 `HAL_RTC_Init` 不使用这个字段（它是 F4 的），且 `hrtc` 在 `.bss` 段上电清零，所以不影响。

---

## 5. 为什么要有"日历"这件事

F1 的 RTC 只有计数器，没有硬件日历。那"日历寄存器"的意义在哪（对应 F4+ 系列）：

- **断电时 CPU 是关的**：硬件日历让 RTC 自己会"翻页"（月末进位、闰年加一天），不依赖 CPU；
- **省电**：换算日期要跑代码耗电流，硬件直接维护，RTC 待机电流可低到 µA 级；
- **省心**：闰年/大小月规则硬件一次做对，开发者不用自己写。

本工程是 F1，所以这层"日历"是用软件（`gmtime`/`mktime`）补上的——这正是 F1 和 F4+ 最大的使用差异。

---

## 6. 一句话总结

F1 的 RTC = **一个靠 LSE 晶振驱动、VBAT 电池续命的 32 位秒计数器**，配合 `struct tm` + `mktime`/`gmtime` 做时间换算，用备份寄存器当"已初始化"持久标记。
