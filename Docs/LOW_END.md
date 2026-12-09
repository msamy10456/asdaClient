# Low-End Settings (branch `feature/low-end-settings`)

**Status: UNTESTED.** All changes here are config-only and have not been built or run.
Verify on a Windows machine before merging to `main`.

## What is heavy on weak devices (from repo inspection, 2026-12-08)

The engine is **Unreal Engine 5.8** (`AsdaReborn.uproject`, `EngineAssociation: "5.8"`),
DX12 (SM6) with a DX11 (SM5) fallback compiled.

1. **First launch forces preset High (2) with no hardware probe.**
   `UAsdaVideoSettingsSubsystem::kDefaultPreset = 2`, `asda.Video.AutoDetect` defaults to 0.
   A weak laptop starts at High: Lumen GI on (`sg.GlobalIlluminationQuality=2` ->
   `r.Lumen.DiffuseIndirect.Allow=1`), Lumen reflections (project default
   `r.ReflectionMethod=1`), CSM 4x2048 shadows. This is the single biggest problem
   for weak devices.
2. **Lumen everywhere in project defaults** (`Config/DefaultEngine.ini`):
   `r.DynamicGlobalIlluminationMethod=1`, `r.ReflectionMethod=1`,
   `r.GenerateMeshDistanceFields=True`, `r.AllowStaticLighting=False` (fully dynamic
   lighting, nothing baked). On Low these are mostly bypassed by scalability
   (`r.Lumen.DiffuseIndirect.Allow=0`, `r.DistanceFieldAO=0`), so the Low preset is fine -
   the problem is that weak machines never land on Low.
3. **Default resolution scale 100% at 1920x1080** (`Config/DefaultGameUserSettings.ini`).
   The bench ladder already supports 71/87% steps, but first run renders full-res.
4. Owner-tuned view distance is 25% beyond author defaults
   (`asda.Cull.Scale=1.2571` in `DefaultEngine.ini`) - intentional, not touched.

The existing **Low preset is already well tuned** (`Config/DefaultScalability.ini`):
Lumen off, VSM off, CSM 1x512, shadow distance 0.4, no contact shadows, no DF shadows,
mip bias 1, aniso 2, FXAA. No changes needed there.

## What this branch changes

- `Config/DefaultEngine.ini` `[SystemSettings]`: added `asda.Video.AutoDetect=1`
  so first launch runs the hardware benchmark and weak PCs start at Low/Medium
  instead of forced High. Rollback: delete the line.
- This document. Nothing else. `main` is untouched.

## How to test on Windows

1. `git fetch && git checkout feature/low-end-settings`
2. Simulate first run: close the game, delete the user settings
   (`Saved/Config/Windows/GameUserSettings.ini` under the project, or the packaged
   build's Saved folder).
3. Run the game (editor PIE is enough for the probe; packaged build for real numbers).
4. Check in the console that the chosen preset matches the hardware
   (weak iGPU should land on Low or Medium, not High).
5. Measure: `stat fps`, `stat unit` on the alpen map; compare against `main`.
   The repo also ships a bench config (`[AsdaBench]` in `DefaultGame.ini`).
6. Manual fallback if the probe misbehaves: settings menu -> preset Low,
   resolution scale 71-87%.

## Should the game move to another engine?

Honest answer: **no**. Moving the client off Unreal is a full rewrite of everything in
`Source/` (networking, UI, combat, world, anti-cheat) - months of work, and the server
protocol work stays but every client feature must be redone. UE 5.8 already scales down
to iGPU (the repo's own hardware probe measured an iGPU at 71% resolution scale), and the
Low preset already disables the expensive features (Lumen, VSM, DF shadows). The realistic
path for weak devices is what this branch does: get weak machines onto Low automatically,
then tune resolution scale. An engine switch would cost more than it saves.

---

# اعدادات الاجهزة الضعيفة (فرع `feature/low-end-settings`)

**الحالة: غير مُختبر.** كل التغييرات هنا ملفات اعداد فقط، لم يتم بناؤها او تشغيلها.
لازم التجربة على جهاز ويندوز قبل الدمج في `main`.

## ايه اللي تقيل على الاجهزة الضعيفة

اللعبة على **Unreal Engine 5.8** (`AsdaReborn.uproject`)، DX12 مع دعم DX11.

1. **اول تشغيل بيفرض جودة High من غير فحص للجهاز.** الجهاز الضعيف بيبدأ على High:
   اضاءة Lumen شغالة وظلال تقيلة. دي اكبر مشكلة.
2. **Lumen شغال في اعدادات المشروع** (اضاءة وانعكاسات ديناميكية بالكامل، مفيش اضاءة مخبوزة).
   في وضع Low دي بتتقفل فعلا، المشكلة ان الاجهزة الضعيفة مش بتوصل لـ Low اصلا.
3. **دقة العرض الافتراضية 100% على 1920x1080.**

وضع Low الموجود اصلا مظبوط كويس (`Config/DefaultScalability.ini`): Lumen مقفول،
ظلال خفيفة 1x512، مفيش VSM. مفيش حاجة محتاجة تتغير فيه.

## اللي اتغير في الفرع ده

- `Config/DefaultEngine.ini`: اتضاف `asda.Video.AutoDetect=1` عشان اول تشغيل يقيس
  الجهاز ويختار Low/Medium على الاجهزة الضعيفة بدل High. التراجع: امسح السطر.
- الملف ده. ولا حاجة تانية. فرع `main` زي ما هو.

## تجربة على ويندوز

1. `git fetch && git checkout feature/low-end-settings`
2. امسح `Saved/Config/Windows/GameUserSettings.ini` عشان تحاكي اول تشغيل.
3. شغل اللعبة وشوف الجودة اللي اتختارت (جهاز ضعيف المفروض Low او Medium مش High).
4. قس بـ `stat fps` و `stat unit` على خريطة alpen وقارن بفرع `main`.
5. لو الفحص مش مظبوط: من الاعدادات اختار Low ودقة العرض 71-87%.

## هل ننقل اللعبة لمحرك تاني؟

بصراحة: **لا**. نقل الكلاينت من Unreal يعني اعادة كتابة كل حاجة في `Source/`
(شبكة، واجهة، قتال، عالم، حماية) - شهور شغل. والسيرفر يفضل زي ما هو لكن كل ميزة
في الكلاينت لازم تتعمل من الصفر. Unreal 5.8 بينزل بالفعل لكروت الشاشة المدمجة،
ووضع Low بيقفل الحاجات التقيلة. الطريق الواقعي هو اللي الفرع ده بيعمله:
الاجهزة الضعيفة تدخل على Low تلقائيا.
