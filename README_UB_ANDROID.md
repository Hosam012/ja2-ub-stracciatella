# JA2: Unfinished Business — Stracciatella (Android & Desktop)

نسخة معدّلة من مشروع **JA2 Stracciatella** مخصّصة لدعم تشغيل لعبة **Jagged Alliance 2: Unfinished Business (JA2:UB)** على أندرويد والكمبيوتر.

---

## التعديلات المضافة لدعم Unfinished Business

1. **طبقة نظام الملفات الافتراضي (Rust VFS) — [`rust/stracciatella/src/vfs/`](rust/stracciatella/src/vfs/):**
   - اكتشاف تلقائي لنسخة `JA2: Unfinished Business` (عند وجود `Data/Campaigns/Unfinished Business/MAPS.SLF` أو `binarydata/ja25prof.dat`).
   - تركيب أرشيف خرائط الحملة `Data/Campaigns/Unfinished Business/MAPS.SLF` تلقائيًا على المسار `maps/` عبر `SlfFs::new_with_prefix`.
   - طبقة `UbAliasFs` (`rust/stracciatella/src/vfs/ub.rs`) لتحويل ملفات البيانات تلقائيًا:
     - `binarydata/prof.dat` ← `binarydata/ja25prof.dat`
     - `binarydata/itemdesc.edt` ← `binarydata/itmdsc25.edt`
     - `binarydata/aimpol.edt` ← `binarydata/aimpol25.edt`
     - `binarydata/quests.edt` ← `binarydata/quests25.edt`
   - تفعيل تلقائي لحزمة بيانات UB المدمجة `assets/mods/unfinished-business/data` (على الكمبيوتر وداخل ملف APK على أندرويد).

2. **تعديلات محرك C++ — [`src/game/`](src/game/):**
   - `MainMenuScreen.cc`: تجنّب الخطأ الناتج عن عدم وجود `loadscreens/ja2logo.sti` في نسخة UB وعرض مؤشر `[Unfinished Business]` في القائمة الرئيسية.
   - `Loading_Screen.cc`: الرجوع التلقائي إلى `ls_daygeneric.sti` / `ls_nightgeneric.sti` إذا طُلبت شاشة تحميل غير موجودة في UB.
   - `WorldDef.cc` و `Map_Information.cc`: التعرف السليم على خرائط UB ذات الإصدار `5.26` (مع دعم 70 Tileset الموجود في `WorldDat.cc`).

3. **حزمة بيانات Unfinished Business المدمجة — [`assets/mods/unfinished-business/`](assets/mods/unfinished-business/):**
   - تهيئة خريطة **Tracona** الكاملة (16 قطاعًا سطحيًا `H7..K16` + 8 قطاعات تحت الأرض `I13_B1..L15_B3`).
   - ضبط قطاع البداية على `H7` (موقع تحطم المروحية) وتفعيل موقع `M.E.R.C.` من اليوم الأول.
   - إضافة المرتزقة الجدد (**Gaston** و **Stogie**) إلى قائمة `M.E.R.C.`، وأسلحة وذخائر وأدوات UB الجديدة (`Barrett M82A2`، `H&K PSG1`، `L85A1`، `TAR-21`، `VAL Silent`، `Calico M-960A / M950 / M900`، `Micro Uzi`، `Hartford 6`، عيار `.50`، وجهاز إرسال اللابتوب، وتعليمات موريس...).
   - ربط شاشات التحميل الخاصة بـ UB من `LOADSCREENS.SLF`.

4. **تطبيق أندرويد — [`android/`](android/):**
   - معرّف حزمة مستقل `io.github.ja2stracciatella.ub` واسم تطبيق `JA2: Unfinished Business` (يمكن تثبيته بجانب نسخة JA2 العادية دون تعارض).
   - فحص وجود `Data/Campaigns/Unfinished Business/MAPS.SLF` في `GameDir.kt`.

---

## طريقة استخراج ملف APK للأندرويد

### الطريقة 1 (الأسهل — بدون تثبيت Android Studio على جهازك): عبر GitHub Actions
1. أنشئ مستودعًا (Repository) جديدًا على حسابك في GitHub (مثل `ja2-ub-stracciatella`).
2. ارفع هذا المجلد إليه:
   ```bash
   git remote set-url origin https://github.com/<USERNAME>/ja2-ub-stracciatella.git
   git push -u origin master
   ```
3. افتح تبويب **Actions** في مستودعك على GitHub، ثم اختر Workflow باسم **Build JA2-UB Android APK**.
4. عند انتهاء البناء، نزّل ملف **APK** مباشرة من قسم **Artifacts** (`ja2-ub-stracciatella-android-apk`) وثبّته على هاتفك.

### الطريقة 2 (البناء محليًا على الكمبيوتر)
المتطلبات: JDK 18 + Android SDK/NDK (`29.0.14206865`) + CMake + Ninja + Rust (`1.85.1`) مع أهداف أندرويد:
```bash
rustup target add armv7-linux-androideabi aarch64-linux-android i686-linux-android x86_64-linux-android
cd android
./gradlew assembleDebug
```
ستجد ملف الـ APK الناتج في `android/app/build/outputs/apk/debug/app-debug.apk`.

---

## طريقة التشغيل على أندرويد
1. انسخ مجلد لعبتك **JA2 - Unfinished Business** بالكامل إلى ذاكرة الهاتف (مهم جدًا أن يشمل مجلد `Data/` وبداخله `Data/Campaigns/Unfinished Business/MAPS.SLF` وجميع ملفات `.SLF`).
2. افتح تطبيق **JA2: Unfinished Business**، واختر المجلد من تبويب **Data**، ثم اختر الإصدار **English**.
3. اضغط زر التشغيل (Play) — سيتعرف المحرك تلقائيًا على ملفات UB ويشغّل حملة Tracona!
