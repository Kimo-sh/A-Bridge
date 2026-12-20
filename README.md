# Wizky

**Wizky** is an experimental hybrid Android-application compatibility project for **Windows 10/11 x64**.

## فكرة المشروع

الهدف هو بناء طبقة تشغيل وتوافق تسمح بتشغيل تطبيقات Android على Windows x64، مع الاستفادة من مكونات Android المناسبة بدلاً من إعادة اختراع النظام بالكامل. الفكرة ليست مجرد تحويل ملف APK أو ترجمة تعليمات المعالج؛ فالتوافق الحقيقي يحتاج إلى بيئة Android Runtime، وواجهات Android Framework، والخدمات، ومكتبات JNI/Bionic، والرسوميات والصوت والإدخال وإدارة دورة حياة التطبيق.

التصميم المقترح تدريجياً:
1. **Wizky Inspector:** فحص APK بأمان واستخراج معلومات الحزمة وManifest وDEX والمكتبات الأصلية.
2. **Runtime feasibility:** إعداد نموذج أولي لبيئة Android معزولة يمكن التحكم بها من Windows.
3. **Compatibility bridge:** بناء واجهات الربط بين Windows وبيئة Android، ثم اختبار JNI والخدمات والرسوميات.
4. **App manager:** تثبيت التطبيقات وتشغيلها وإيقافها وعرض السجلات وإدارة الملفات والنوافذ.

**الحالة الحالية بوضوح:** Wizky لا يشغّل تطبيقات Android بعد. الموجود حالياً هو نموذج أولي لفحص APK وتحليل بعض بيانات Manifest وDEX، إضافة إلى تقرير أولي عن قدرات جهاز Windows. تشغيل APK فعلياً هو الهدف المستقبلي وليس ميزة منجزة.

## نسبة التقدم

<details>
<summary>تقدير التقدم العام: 20%</summary>

هذه نسبة تقديرية هندسية من نطاق المشروع الكامل، وليست نسبة نجاح الاختبارات أو جاهزية المنتج. أُنجزت قاعدة المستودع، وأداة فحص APK، وتحليل أولي للـManifest وDEX، وتقرير قدرات المضيف واختبارات أولية. ما زال الجزء الأكبر، وخصوصاً بيئة التشغيل وجسر التوافق، غير منفذ.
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
- اختبارات وحدات وتكامل أولية، واختبارات CTest لأمر معلومات المضيف على Windows.
- GitHub Actions للبناء والاختبار على Windows x64 فقط.

## فحص قدرات المضيف

بعد بناء البرنامج على Windows x64:

```powershell
.\build\Release\wizky.exe --host-info
.\build\Release\wizky.exe --host-info --json
```

هذا الفحص يقرأ مؤشرات النظام فقط؛ لا يثبت أن Android runtime متاح، ولا يقوم بإنشاء آلة افتراضية أو تشغيل تطبيقات. ظهور `runtime_backend_ready: false` متوقع حالياً لأن محرك التشغيل لم يُدمج بعد.

## ما لم يُنفذ بعد
- تشغيل APK أو تنفيذ DEX.
- دمج Android Runtime (ART) أو بيئة Android ضيف معزولة.
- Android Framework وBinder وخدمات النظام.
- توافق JNI وBionic وتحميل المكتبات الأصلية.
- ترجمة تعليمات CPU أو ربط الرسوميات والصوت والإدخال.
- مدير تثبيت وتشغيل ودورة حياة التطبيقات.
- حزمة تثبيت وإصدار قابل للتوزيع.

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
ملفات APK مدخلات غير موثوقة؛ الفاحص لا ينفذ DEX ولا يحمل مكتبات APK. راجع [SECURITY.md](SECURITY.md). لم يتم اختيار ترخيص للمستودع بعد، لذلك لا تفترض أن إعادة استخدام الشيفرة متاحة دون قيود.

## التواصل

- **Facebook:** https://www.facebook.com/share/1CdUPA85Fz/
- **WhatsApp:** https://wa.me/213696346514?s=t
