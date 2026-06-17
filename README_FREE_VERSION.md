# NeverTrace - Free Version (بدون سرور)

## تغییرات انجام شده

### 1. حذف بخش‌های مربوط به سرور (Heartbeat و Authentication)
- **Init.h**: کلاس `Heartbeat` ساده‌سازی شد - دیگر نیازی به لایسنس و احراز هویت نیست
- **NetworkImplementation.cpp**: تمام ارتباطات با سرور غیرفعال شد
- فایل‌های stub برای سازگاری ایجاد شدند

### 2. هماهنگی درایور Spectre با کد بیس
- **shared_defs.h**: ساختار `Requests` با درایور SharedMemorySpectre هماهنگ شد
- **DriverComm.hpp**: پروتکل ارتباطی از طریق Registry + Shared Memory تنظیم شد
- عملگرهای اصلی:
  - `OP_R` (1): خواندن حافظه
  - `OP_W` (2): نوشتن در حافظه
  - `OP_BASE` (51): دریافت آدرس پایه پروسس
  - `OP_MODULE` (52): دریافت آدرس ماژول بر اساس نام
  - `OP_CR3` (4): دریافت CR3
  - `OP_PEB` (31): دریافت PEB
  - `OP_EXIT` (420): خروج

### 3. فایل Batch Helper
فایل `run_nevertrace.bat` ایجاد شد که:
1. بررسی می‌کند که با دسترسی Administrator اجرا شود
2. اسکریپت پایتون `embed_spectre_driver.py` را اجرا می‌کند تا درایور باینری را در cfg.h قرار دهد
3. پروژه NeverTrace-kernel را بیلد می‌کند
4. پروژه NeverTrace-usermode را بیلد می‌کند
5. برنامه را با آرگومان‌های مناسب اجرا می‌کند

### 4. نحوه استفاده

#### پیش‌نیازها:
- Visual Studio 2022 با پشتیبانی از C++
- Windows SDK
- درایور کامپایل شده SharedMemorySpectre (فایل .sys)
- دسترسی Administrator

#### مراحل:
1. درایور SharedMemorySpectre را کامپایل کنید (x64 Release)
2. فایل `.sys` تولید شده را در یکی از مسیرهای زیر قرار دهید:
   - `SharedMemorySpectre-main/x64/Release/KernelMode.sys`
   - `SharedMemorySpectre-main/x64/Debug/KernelMode.sys`
   - یا مسیر دلخواه و اجرای `python embed_spectre_driver.py path/to/driver.sys`

3. فایل `run_nevertrace.bat` را به عنوان Administrator اجرا کنید

#### ساختار فایل‌های جدید:
```
/workspace/
├── run_nevertrace.bat              # فایل batch برای بیلد و اجرا
├── embed_spectre_driver.py         # اسکریپت پایتون برای امبد کردن درایور
├── README_FREE_VERSION.md          # این فایل
├── NeverTrace-usermode/
│   └── Core/
│       ├── Init_Heartbeat_Free.h   # نسخه ساده‌سازی شده Heartbeat
│       └── NetworkImplementation_Free.cpp  # نسخه بدون سرور
└── NeverTrace-kernel/
    └── shared_defs.h               # تعاریف مشترک با درایور
```

### 5. نکات مهم

- **بدون نیاز به لایسنس**: نسخه رایگان هیچ گونه احراز هویتی نیاز ندارد
- **درایور Spectre**: از درایور SharedMemorySpectre استفاده می‌شود که از طریق MDL mapping کار می‌کند
- **حافظه مشترک**: ارتباط بین usermode و kernelmode از طریق Shared Memory و Registry انجام می‌شود
- **امنیت**: هنوز هم چک‌های Anti-VM و Anti-Debug فعال هستند

### 6. عیب‌یابی

اگر با خطا مواجه شدید:
1. مطمئن شوید که به عنوان Administrator اجرا می‌کنید
2. بررسی کنید که Secure Boot و HVCI غیرفعال باشند
3. درایور Spectre باید درست کامپایل شده باشد
4. پروسس هدف (cs2.exe) باید در حال اجرا باشد

### 7. تماس

برای مشکلات و سوالات به دیسکورد رسمی مراجعه کنید.
