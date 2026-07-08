# Simple Unix Shell (myshell)

## توضیحات
یک Shell ساده پیاده‌سازی شده با C++ برای سیستم‌عامل‌های Unix/Linux.  
این پروژه برای درس سیستم‌عامل طراحی شده است.

## قابلیت‌ها
-  اجرای دستورات خارجی (ls, pwd, date, ...)
-  مدیریت تاریخچه (history, !n, clearhistory)
-  ذخیره و بازیابی تاریخچه در فایل
-  هدایت ورودی و خروجی (< , > , >>)
-  پایپ (pipe) تکی و چندتایی
-  اجرای دستورات در پس‌زمینه (&)
-  تکمیل خودکار با Tab
-  پرامپت رنگی با نمایش مسیر جاری
-  مدیریت خطاهای کامل


## پیش‌نیازها
<div dir="ltr">

sudo apt update
sudo apt install build-essential libreadline-dev

</div>
## برای کامپایل و اجرا

<div dir="ltr">

g++ -std=c++11 myshell.cpp -o myshell -lreadline
./myshell

</div>

## نحوه استفاده

در ادامه چند نمونه از کار با Shell آورده شده است:

```bash

/home/pourya/Desktop $ ls                    # اجرای دستور ساده
/home/pourya/Desktop $ ls > files.txt        # هدایت خروجی به فایل
/home/pourya/Desktop $ sort < input.txt      # هدایت ورودی از فایل
/home/pourya/Desktop $ ls | wc               # پایپ
/home/pourya/Desktop $ ls | grep cpp | sort  # چند پایپ
/home/pourya/Desktop $ sleep 10 &            # اجرای پس‌زمینه
/home/pourya/Desktop $ history               # نمایش تاریخچه
/home/pourya/Desktop $ !3                    # اجرای مجدد دستور شماره ۳
/home/pourya/Desktop $ clearhistory          # پاک کردن تاریخچه
/home/pourya/Desktop $ cd ..                 # تغییر دایرکتوری
/home/pourya/Desktop $ exit                  # خروج

```

## فراخوانی‌های سیستمی استفاده شده

| فراخوانی  | کاربرد                                     |
| --------- | ------------------------------------------ |
| `fork()`    | ایجاد فرآیند فرزند                         |
| `execvp()`  | جایگزینی برنامه در فرآیند فرزند            |
| `waitpid()` | انتظار والد برای پایان فرآیند فرزند        |
| `pipe()`    | ایجاد لوله برای ارتباط بین فرآیندها        |
| `dup2()`    | کپی file descriptor برای هدایت ورودی/خروجی |
| `open()`    | باز کردن فایل برای redirection             |
| `close()`   | بستن file descriptor                       |
| `chdir()`   | تغییر دایرکتوری جاری                       |
| `getcwd()`  | دریافت مسیر دایرکتوری جاری                 |

## کتابخانه‌های استفاده شده

| کتابخانه                             | کاربرد                                 |
| ------------------------------------ | -------------------------------------- |
| `<readline/readline.h>`              | خواندن ورودی با قابلیت ویرایش          |
| `<readline/history.h>`               | مدیریت تاریخچه readline                |
| `<unistd.h>`                         | فراخوانی‌های سیستمی (fork, exec, pipe) |
| `<sys/wait.h>`                       | waitpid                                |
| `<fcntl.h>`                          | open, O_RDONLY, O_WRONLY و ...         |
| `<dirent.h>`                         | خواندن دایرکتوری برای تکمیل خودکار     |
| `<csignal>`                          | مدیریت سیگنال‌ها                       |
| `<iostream>`, `<string>`, `<vector>` | امکانات استاندارد C++                  |

## ساختار فایل

```
prject/
├── myshell.cpp        # کد اصلی پروژه
├── myshell            # فایل اجرایی (پس از کامپایل)
├── README.md          # این فایل راهنما
├── .shell_history     # فایل ذخیره تاریخچه (خودکار)
└── out.txt            # فایل برای تست خروجی و ورودی دستورات هدایت
```

## نکات

- تاریخچه پس از هر دستور به صورت خودکار در فایل `shell_history.` ذخیره می‌شود.
- با Arrow Up/Down می‌توان تاریخچه را مرور کرد.
- با Tab می‌توان نام فایل‌ها را تکمیل خودکار کرد.
- تمام پیام‌های خطا به رنگ قرمز نمایش داده می‌شوند.

## نویسنده
پوریا اردستانی سامانی- درس آزمایشگاه سیستم‌عامل  
خرداد ۱۴۰۵


