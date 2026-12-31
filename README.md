# Wizky — برنامج إدارة وتشغيل تطبيقات Android على Windows

**Wizky هو برنامج Windows x64 تجريبي تم التحقق عملياً من وظائفه الأساسية على Windows 10**، صُمّم لفحص ملفات APK وإدارة تطبيقات Android عبر محاكي Android الرسمي. يعمل على Windows 10/11 بنواة 64 بت، ويضم أداة فحص سطر أوامر وواجهة رسومية أولية لإدارة التطبيقات.

## تعريف البرنامج

Wizky برنامج مساعد يربط بيئة Windows بمحاكي Android خارجي، ويوفر أدوات لفحص ملفات APK، واكتشاف Android SDK وADB، وتشغيل المحاكي، وتثبيت التطبيقات وإطلاقها، وعرض الحزم المثبتة وتفاصيلها. الهدف طويل المدى هو تطوير طبقة توافق أكثر تكاملاً، لكن هذا الإصدار لا يقدم بعد تشغيل Android أصلياً مستقلاً ولا يضمن توافق جميع التطبيقات.

## الوظائف الحالية

1. **فحص APK:** قراءة معلومات الحزمة وAndroidManifest وDEX والمكتبات الأصلية دون تنفيذ محتوى APK.
2. **إدارة محاكي Android:** اكتشاف Android SDK وADB وتشغيل AVD والتحقق من اكتمال الإقلاع.
3. **إدارة التطبيقات:** تثبيت APK وتشغيل التطبيق وعرض التطبيقات المثبتة وتفاصيل الحزمة وإيقاف المحاكي عبر ADB.
4. **واجهة Windows:** مدير تطبيقات Win32 أولي يتيح تنفيذ المهام الأساسية من نافذة رسومية.

**الحالة الحالية بوضوح:** Wizky برنامج أولي قابل للبناء والتشغيل على Windows x64. أكد اختبار المستخدم على Windows 10 عمل الوظائف الأساسية: اتصال ADB، تحديث قائمة التطبيقات، تثبيت APK، اكتشاف التطبيق المثبت، تشغيله من المدير، عرض تفاصيله، وإيقاف المحاكي وإعادة تشغيله. اجتاز بناء Windows x64 وفحوص CI وفحص CodeQL على commit `55a086dabc11189e69a4c4912abfe15bb55b3e89` بتاريخ 2026-12-31. اكتمال فحص CodeQL بنجاح يعني أن التحليل انتهى دون فشل في سير العمل؛ ولا يعني وحده عدم وجود تنبيهات أمنية، لذا يجب مراجعة تنبيهات المستودع بشكل منفصل. لا يدّعي البرنامج حالياً تشغيل Android أصلياً مستقلاً أو ضمان توافق جميع التطبيقات.

## نسبة التقدم

<details>
<summary>تقدير التقدم العام: 20%</summary>

هذه نسبة تقديرية هندسية من نطاق البرنامج الكامل، وليست نسبة نجاح الاختبارات أو جاهزية الإصدار النهائي. أُنجزت قاعدة المستودع، وأداة فحص APK، وتحليل أولي للـManifest وDEX، وتقرير قدرات المضيف، واكتشاف SDK، وتحكم تجريبي عبر ADB لإدارة محاكي واحد وتثبيت التطبيقات وتشغيلها وفحصها. ما زال الجزء الأكبر، وخصوصاً جسر التوافق الأصلي والواجهة الرسومية ودورة حياة التطبيقات، غير منفذ.
</details>

## ما يعمل حالياً

- أداة CLI مكتوبة بـ C++20.
- تعداد محتويات APK عبر libzip مع حدود لعدد الملفات وحجم القراءة.
- قراءة AndroidManifest.xml بصيغة Android Binary XML واستخراج بيانات أساسية مثل اسم الحزمة والإصدار وبعض معلومات SDK والأذونات والمكوّنات.
- فحص بنية ترويسة DEX وجداولها الثابتة وبعض بيانات map-list.
- التحقق من Adler-32 لبيانات DEX مع إظهار نتيجة سلامة checksum في التقارير النصية وJSON.
- التعرف على مجلدات ABI الشائعة داخل APK.
- تقارير نصية وJSON لفحص APK.
- أمر `--host-info` يعرض نظام المضيف ومعماريته وحالة الافتراضية واكتشاف Hypervisor، مع مخرج JSON.
- اكتشاف Android SDK Emulator وADB من `ANDROID_SDK_ROOT` أو `ANDROID_HOME` أو مسار SDK محدد عبر الواجهة البرمجية.
- أمر `--emulator-info [--json]` لفحص توفر المحاكي وADB دون تشغيلهما.
- أمر `--emulator-start <avd-name>` للتحقق من تسريع المحاكي واسم AVD ثم تشغيله وانتظار حالة ADB وإشارة اكتمال إقلاع Android. يرفض الأمر المتابعة إذا كان هناك محاكي/جهاز متصل مسبقاً لتجنب التحكم في جهاز غير مقصود.
- واجهة تحكم تجريبية عبر ADB لتشغيل AVD وتثبيت APK وإطلاق التطبيق وإيقاف المحاكي؛ ترفض اختيار جهاز غير محدد عند اتصال عدة محاكيات.
- مدير تطبيقات Win32 أولي يعرض الحزم المثبتة، ويتيح تثبيت APK وتشغيل الحزمة المحددة وعرض تفاصيلها من `dumpsys package` وإيقاف المحاكي بعد التأكيد. العمليات تعمل في خيط خلفي.
- اختبارات وحدات وتكامل أولية، وفحوص GitHub Actions للبناء والاختبار على Windows x64.

## تجهيز وتشغيل Android Emulator

المتطلبات:
- Windows 10/11 x64.
- Android Studio أو Android SDK Command-line Tools مع Android Emulator وAndroid SDK Platform-Tools.
- إنشاء AVD مناسب (يفضل صورة نظام x86_64).
- تفعيل Virtualization من BIOS/UEFI وتثبيت Windows Hypervisor Platform عند الحاجة.
- قبول تراخيص Android SDK من خلال أدوات Android الرسمية.

اضبط متغير البيئة `ANDROID_SDK_ROOT` ليشير إلى مجلد Android SDK، مثلاً:

```powershell
$env:ANDROID_SDK_ROOT = "$env:LOCALAPPDATA\Android\Sdk"
```

بعد بناء Wizky:

```powershell
.\build\Release\wizky.exe --emulator-info
.\build\Release\wizky.exe --emulator-info --json
```

اعرض أسماء أجهزة AVD المتاحة باستخدام أداة Android Emulator الرسمية:

```powershell
& "$env:ANDROID_SDK_ROOT\emulator\emulator.exe" -list-avds
```

ثم ابدأ AVD بالاسم المطابق تماماً:

```powershell
.\build\Release\wizky.exe --emulator-start "اسم_AVD"
```

يبدأ الأمر المحاكي كعملية منفصلة وينتظر حتى ثلاث دقائق للتحقق من اتصال ADB واكتمال إقلاع Android. أغلق أي أجهزة Android/محاكيات متصلة مسبقاً قبل تشغيله. إذا فشل فحص التسريع أو لم يكتمل الإقلاع، يعرض البرنامج سبب الفشل بدلاً من الإبلاغ عن نجاح زائف.

**حدود هذه المرحلة:** اختُبرت الوظائف الأساسية عبر ADB على Windows 10 مع محاكي Android. اختيار النشاط تلقائياً، جمع السجلات، إدارة الملفات والنوافذ، وجسر التوافق الأصلي ما زالت مراحل لاحقة.

## فحص قدرات المضيف

بعد بناء البرنامج على Windows x64:

```powershell
.\build\Release\wizky.exe --host-info
.\build\Release\wizky.exe --host-info --json
```

هذا الفحص يقرأ مؤشرات النظام والـADB backend التجريبي. `runtime_backend_integrated` يعني أن جسر ADB موجود في البرنامج، أما `runtime_backend_available` فيعني أن ADB عُثر عليه في SDK؛ و`guest_running` يبين وجود محاكي واحد متصل.

## ما لم يُنفذ بعد في البرنامج

- تحسين واجهة مدير التطبيقات بإضافة أسماء العرض والأيقونات والسجلات التفصيلية.
- دمج Android Runtime (ART) أو جسر توافق أصلي.
- Android Framework وBinder وخدمات النظام خارج ما يوفره المحاكي الرسمي.
- توافق JNI وBionic وتحميل المكتبات الأصلية ضمن معمارية وسيطة.
- ترجمة تعليمات CPU أو ربط الرسوميات والصوت والإدخال.
- مدير تطبيقات متكامل ودورة حياة كاملة.
- اختبار مُثبّت Windows x64 الذي يُبنى تلقائياً عبر Inno Setup ضمن GitHub Actions، ثم نشر إصدار توزيع مستقر بعد اجتياز الاختبارات.

## التثبيت على Windows x64

يُجهّز GitHub Actions حزمة ZIP ومُثبّت Windows x64 باسم `Wizky-Setup-x64.exe` باستخدام Inno Setup. بعد نجاح البناء والاختبارات، نزّل ملف المُثبّت من قسم Artifacts في تشغيل Windows x64 ضمن GitHub Actions. ينشئ المُثبّت اختصاراً في قائمة Start وعلى سطح المكتب، ويضيف مدخلاً لإلغاء التثبيت. يتطلب استخدام وظائف Android وجود Android SDK ومحاكي AVD وADB مُعدّ مسبقاً.

## البناء على Windows x64

المتطلبات: Windows 10/11 x64، Visual Studio 2022 مع C++، CMake 3.20+ وvcpkg.

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

تشغيل الفاحص:

```powershell
.\build\Release\wizky.exe C:\path\to\app.apk
.\build\Release\wizky.exe C:\path\to\app.apk --json
```

## هيكل المستودع

- `include/abridge/`: واجهات C++.
- `src/`: التنفيذ.
- `tests/`: الاختبارات.
- `docs/`: التصميم وخطة بيئة التشغيل.
- `.github/workflows/`: فحوص البناء الآلية.
- `ROADMAP.md`: مراحل التطوير.

## الأمان والترخيص

ملفات APK مدخلات غير موثوقة؛ الفاحص لا ينفذ DEX ولا يحمل مكتبات APK. المحاكي الرسمي يعمل كعملية خارجية منفصلة. راجع [SECURITY.md](SECURITY.md). لم يتم اختيار ترخيص للمستودع بعد، لذلك لا تفترض أن إعادة استخدام الشيفرة متاحة دون قيود.

## التواصل

- **Facebook:** https://www.facebook.com/share/1CdUPA85Fz/
- **WhatsApp:** https://wa.me/213696346514?s=t

## واجهة مدير التطبيقات الرسومية (Windows x64)

أُضيف هدف بناء مستقل باسم `wizky_manager.exe` لواجهة Win32 أولية. تعرض الحزم المثبتة، وتتيح تحديث القائمة، واختيار APK لتثبيته، وإطلاق الحزمة المحددة، وعرض تفاصيلها عبر `dumpsys package`، وإيقاف المحاكي بعد تأكيد المستخدم. تتطلب الواجهة محاكي Android واحداً متصلاً عبر ADB؛ ولا تعرض حالياً أيقونات أو أسماء عرض، وتنفذ عمليات ADB في خيط عمل منفصل حتى تبقى النافذة مستجيبة. تم اختبار التحديث والتثبيت والتشغيل وعرض التفاصيل وإيقاف المحاكي على Windows 10.

بعد البناء على Windows x64 شغّل `build\Release\wizky_manager.exe`.

## ADB runtime controls (Windows x64)

Start the Android guest and check its ADB state:

```powershell
.\build\Release\wizky.exe --runtime-start "Your_AVD_Name"
.\build\Release\wizky.exe --runtime-info --json
```

With exactly one online emulator connected, install an APK, launch its package, and stop the guest:

```powershell
.\build\Release\wizky.exe --install-apk "C:\Apps\sample.apk"
.\build\Release\wizky.exe --launch-app "com.example.sample"
.\build\Release\wizky.exe --runtime-stop
```

ADB operations fail closed if zero or multiple emulator devices are online. Installation and launch occur inside the Android guest; Wizky does not execute APK code on Windows. This is an early ADB integration prototype, not a native Android runtime or a guarantee of app compatibility. A configured Windows x64 Android SDK, valid AVD and working hardware acceleration are required.

### عرض التطبيقات المثبتة

بعد تشغيل محاكي Android واحد وربطه عبر ADB، يمكن عرض تطبيقات الطرف الثالث المثبتة:

```powershell
wizky.exe --list-apps
wizky.exe --list-apps --json
```

يعتمد الأمر على `adb shell pm list packages -3`، ويعرض أسماء الحزم كما يرجعها Android. لا يثبت الأمر تطبيقات ولا يغير بيانات الضيف. يجب إبقاء محاكي واحد فقط متصلاً لتجنب اختيار جهاز غير مقصود. تم التحقق من اكتشاف التطبيقات عملياً ضمن تجربة Windows 10.

### تفاصيل تطبيق مثبت

لعرض معلومات الحزمة التي يوفرها Android عبر Package Manager:

```powershell
wizky.exe --app-info com.example.sample
wizky.exe --app-info com.example.sample --json
```

يعرض الأمر مخرجات `adb shell dumpsys package` للحزمة المطلوبة، مثل بيانات الإصدار ومعلومات التثبيت والصلاحيات المتاحة بحسب إصدار Android. يجب إدخال معرّف حزمة صالح، والاتصال بمحاكي واحد فقط. يمكن إضافة `--json` للحصول على غلاف JSON يتضمن حالة العملية ورمز النتيجة واسم الحزمة ومخرجات التشخيص الخام. تبقى المخرجات الخام مخصصة للتشخيص وليست واجهة بيانات مستقرة بين إصدارات Android.

### تشخيص الحزم غير المثبتة

يرجع الأمر `--app-info` رمز `package_not_found` عندما يصرّح Android بأن الحزمة غير مثبتة، بدلاً من عرض رسالة النظام على أنها تفاصيل ناجحة.

## Nemotron local developer agent — planned security model

The security boundary and implementation milestones for controlled local coding access are documented in [docs/NEMOTRON_LOCAL_AGENT_SECURITY.md](docs/NEMOTRON_LOCAL_AGENT_SECURITY.md). The Manager now has a workspace picker and lets the user attach one selected project file (up to 256 KiB) after confirming that its contents will be sent to NVIDIA. The workspace-guard library provides bounded file listing/read/write with traversal and reparse-point checks plus CI tests. Nemotron still cannot browse files autonomously, apply edits, or execute commands.

## NVIDIA Nemotron AI Engineering Assistant (experimental)

Wizky Manager includes an optional AI window connected to NVIDIA's hosted
OpenAI-compatible Chat Completions API. Configure the key once for your Windows user:

1. Create an API key from the NVIDIA model page:
   https://build.nvidia.com/nvidia/nemotron-3-ultra-550b-a55b
2. In PowerShell, run: `setx NVIDIA_API_KEY "YOUR_NVIDIA_API_KEY"`
3. Close and reopen Wizky Manager. Never commit the key or share it in screenshots.
4. Open **AI Assistant** and choose one of three modes:
   - **General Assistant:** Wizky and Android usage questions.
   - **Developer Mode — Code & Fix:** C++20/Win32 engineering, code review, implementation guidance, patch proposals, and regression tests.
   - **Troubleshooting:** structured diagnosis of Windows, Android SDK, ADB, emulator, and Wizky errors.

Developer Mode is the default. It is instructed to provide concrete file-level changes,
unified diffs, and build/test steps while distinguishing verified facts from assumptions.
Troubleshooting mode prioritizes root-cause analysis and safe diagnostic steps.

**Important current limitation:** Nemotron is not yet an autonomous local coding agent.
You can select a workspace and manually attach one file (up to 256 KiB) after confirming
that its contents will be sent to NVIDIA with your next message. The assistant does not
browse the workspace automatically, apply model-generated patches, or launch build
commands. Automatic workspace browsing, reviewed patch application, and controlled test
execution are future milestones. Never attach files containing API keys or other secrets.

The key is read from the process environment and is not saved by Wizky. Requests and
conversation content are sent to NVIDIA's hosted endpoint; do not submit secrets or
sensitive data. Network access and NVIDIA model entitlement/quota are required.
