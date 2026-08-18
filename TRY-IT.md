# 🚀 إزاي تجرّب Aura OS دلوقتي

دليل عملي بثلاث مسارات — من الأسرع للأقوى. اختر اللي يناسب جهازك.

---

## المسار 1️⃣ — جرّب من GitHub Actions (مفيش جهاز Linux مطلوب)

أسهل طريقة تجيب ISO حقيقي جاهز للإقلاع — الـ CI يبنيه لك على سيرفرات GitHub:

1. **ارفعه على GitHub** (مرة واحدة):
   ```bash
   # من مجلد المشروع على جهازك
   git remote add origin git@github.com:<يوزرك>/aura-os.git
   git push -u origin main
   ```
2. **أضف سر التوقيع** (مرة واحدة): GitHub → Settings → Secrets → جديد:
   - الاسم: `AURA_RELEASE_KEY` — القيمة: ناتج `openssl genpkey -algorithm ED25519`
3. **اعمل release**: GitHub → Releases → "Draft a new release" → Tag = `v1.0.0`
4. **استنى ~30-60 دقيقة** — هيبني الصورة كاملة وينفذ:
   - ✅ اختبارات كل المكونات (init، compositor، compat، 13 تطبيق)
   - ✅ بناء الـ ISO
   - ✅ **بوابة الإقلاع**: يفشل لو الإقلاع عدى 10 ثوانٍ
   - ✅ SBOM + توقيع Ed25519 + CHANGELOG
5. **حمّل** `auraos.img` أو `rootfs.iso9660` من صفحة الـ release.

---

## المسار 2️⃣ — ابنيه بنفسك على جهاز Linux

المتطلبات: Linux x86_64، **16GB RAM**، **60GB قرص**، الحزم المعتادة.

```bash
git clone https://github.com/<يوزرك>/aura-os && cd aura-os/build

make buildroot-download   # بينزل Buildroot 2026.05.1 المثبت (~1 دقيقة)
make auraos_defconfig     # إعداد المرحلة 6 الكامل
make -j$(nproc)           # البناء الكامل — أول مرة 30-60 دقيقة
```

النتايج في `build/output/images/`:
| الملف | الغرض |
|---|---|
| `auraos.img` | قرص GPT كامل (ESP + root) — للتثبيت المباشر |
| `rootfs.iso9660` | ISO حي للـ USB |
| `SHA256SUMS` | بصمات التحقق |

### تشغيله في QEMU (أسرع تجربة بصرية):
```bash
make run-qemu
# أو مباشرة:
qemu-system-x86_64 -m 4096 -machine q35,accel=kvm -cpu host \
  -drive file=build/output/images/auraos.img,format=raw,if=virtio \
  -device virtio-gpu-pci -display gtk
```
**المتوقع:** شاشة سوداء نقية → سبلاش Aura → شاشة دخول (الـ compositor نفسه) → سطح المكتب بالشريط والـ Dock.

### فلاشة USB حقيقية (تجربة كاملة على جهازك):
```bash
sudo dd if=build/output/images/auraos.img of=/dev/sdX bs=4M status=progress
# ⚠️ تأكد من اسم القرص (sdX) بـ lsblk قبل التنفيذ!
```
اقلع منه من UEFI (عطّل Secure Boot لو الجهاز عنده مشكلة مع المفاتيح الذاتية).

---

## المسار 3️⃣ — جرّب المكونات هنا والآن (الرملة دي)

الرملة هنا مش قادرة تقلّع نظام كامل، لكن المكونات نفسها بتشتغل:

```bash
# 1. واجهات النظام الـ 13 في لقطة واحدة (بالفعل مولّدة):
#    system-apps/docs/system-apps-demo.png — افتحها

# 2. طبقة Windows ضد Wine حقيقي (لو عندك wine64 + mingw):
cd compat-layer && cargo build --release && sh tests/e2e.sh

# 3. الـ compositor headless (لو wlroots مثبت):
cd ../compositor && make && \
  WLR_BACKENDS=headless WLR_RENDERER=pixman ./bin/aura-shell

# 4. اختبارات الوحدات كلها:
cd ../init && make check
cd ../system-apps && make test
```

---

## 📦 تحميل المشروع من الرملة

الملف **`aura-os-complete.tar.gz`** في مجلد الـ workspace — فيه الريبو كامل
**(بالتاريخ: 42 commit)** جاهز للرفع:

```bash
tar xzf aura-os-complete.tar.gz && cd aura-os
git log --oneline | head -5    # هتلاقي التاريخ كامل
git remote add origin git@github.com:<يوزرك>/aura-os.git
git push -u origin main
```

SHA256: `9bf1b881614f409e44334e0391a1e91691eece24b5070ee56caf88ee6cf2f05d`

---

## ⚠️ ملاحظات صريحة

- **البناء الكامل (ISO حقيقي)** مش ممكن في الرملة دي — محتاج العتاد (مسار 1 أو 2). كل ما كان قابلًا للتحقق هنا تحقق فعليًا (42 commit باختبارات خضراء).
- **أول إقلاع على عتاد حقيقي** غالبًا هيظهر مشاكل قيادة (GPU/شبكة معينة) — ده طبيعي لأي نظام OS جديد؛ سجلات الإقلاع على `ttyS0` هتقولك إيه بالظبط.
- شعار PlayStation/Apple وغيرهم **ممنوع** — كل الأصول مرسومة عندنا (انظر LEGAL.md).
