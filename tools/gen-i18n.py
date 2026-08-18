#!/usr/bin/env python3
"""Aura OS — i18n catalog generator (45 languages).

Generates system-apps/docs/i18n/<lang>.txt catalogs consumed by the
l10n framework (aura-ui/l10n.c). ar/en carry the full core set; the
rest carry the core UI strings. Translations are community-ready
starting points — native speakers should review each file (see
i18n/README.txt). Uses only the standard library.
"""
import os

OUT = os.path.join(os.path.dirname(__file__), "..", "system-apps", "docs", "i18n")

# (language, rtl, {key: value})
L = {}
def add(code, rtl, **kw):
    L[code] = (rtl, kw)

add("en", 0, name="Aura OS", yes="Yes", no="No", open="Open",
    cancel="Cancel", close="Close", save="Save", search="Search",
    settings="Settings", about="About This Aura",
    applications="Applications", hello="Hello", help="Help")
add("ar", 1, name="أورا أو إس", yes="نعم", no="لا", open="فتح",
    cancel="إلغاء", close="إغلاق", save="حفظ", search="بحث",
    settings="الإعدادات", about="حول أورا",
    applications="التطبيقات", hello="مرحبًا", help="مساعدة")
add("es", 0, name="Aura OS", yes="Sí", no="No", open="Abrir",
    cancel="Cancelar", close="Cerrar", save="Guardar", search="Buscar",
    settings="Ajustes", about="Acerca de Aura",
    applications="Aplicaciones", hello="Hola", help="Ayuda")
add("fr", 0, name="Aura OS", yes="Oui", no="Non", open="Ouvrir",
    cancel="Annuler", close="Fermer", save="Enregistrer",
    search="Rechercher", settings="Réglages", about="À propos d'Aura",
    applications="Applications", hello="Bonjour", help="Aide")
add("de", 0, name="Aura OS", yes="Ja", no="Nein", open="Öffnen",
    cancel="Abbrechen", close="Schließen", save="Speichern",
    search="Suchen", settings="Einstellungen", about="Über Aura",
    applications="Programme", hello="Hallo", help="Hilfe")
add("it", 0, name="Aura OS", yes="Sì", no="No", open="Apri",
    cancel="Annulla", close="Chiudi", save="Salva", search="Cerca",
    settings="Impostazioni", about="Informazioni su Aura",
    applications="Applicazioni", hello="Ciao", help="Aiuto")
add("pt", 0, name="Aura OS", yes="Sim", no="Não", open="Abrir",
    cancel="Cancelar", close="Fechar", save="Salvar",
    search="Pesquisar", settings="Ajustes", about="Sobre o Aura",
    applications="Aplicações", hello="Olá", help="Ajuda")
add("ru", 0, name="Аура ОС", yes="Да", no="Нет", open="Открыть",
    cancel="Отмена", close="Закрыть", save="Сохранить",
    search="Поиск", settings="Настройки", about="Об Ауре",
    applications="Приложения", hello="Привет", help="Справка")
add("zh", 0, name="Aura OS", yes="是", no="否", open="打开",
    cancel="取消", close="关闭", save="保存", search="搜索",
    settings="设置", about="关于 Aura",
    applications="应用程序", hello="你好", help="帮助")
add("ja", 0, name="Aura OS", yes="はい", no="いいえ", open="開く",
    cancel="キャンセル", close="閉じる", save="保存", search="検索",
    settings="設定", about="Aura について",
    applications="アプリケーション", hello="こんにちは", help="ヘルプ")
add("ko", 0, name="Aura OS", yes="예", no="아니요", open="열기",
    cancel="취소", close="닫기", save="저장", search="검색",
    settings="설정", about="Aura 정보",
    applications="응용 프로그램", hello="안녕하세요", help="도움말")
add("hi", 0, name="Aura OS", yes="हाँ", no="नहीं", open="खोलें",
    cancel="रद्द करें", close="बंद करें", save="सहेजें",
    search="खोजें", settings="सेटिंग्स", about="Aura के बारे में",
    applications="एप्लिकेशन", hello="नमस्ते", help="सहायता")
add("ur", 1, name="Aura OS", yes="ہاں", no="نہیں", open="کھولیں",
    cancel="منسوخ کریں", close="بند کریں", save="محفوظ کریں",
    search="تلاش", settings="ترتیبات", about="Aura کے بارے میں",
    applications="ایپلیکیشنز", hello="ہیلو", help="مدد")
add("fa", 1, name="Aura OS", yes="بله", no="خیر", open="باز کردن",
    cancel="لغو", close="بستن", save="ذخیره", search="جستجو",
    settings="تنظیمات", about="درباره Aura",
    applications="برنامه‌ها", hello="سلام", help="راهنما")
add("tr", 0, name="Aura OS", yes="Evet", no="Hayır", open="Aç",
    cancel="İptal", close="Kapat", save="Kaydet", search="Ara",
    settings="Ayarlar", about="Aura Hakkında",
    applications="Uygulamalar", hello="Merhaba", help="Yardım")
add("nl", 0, name="Aura OS", yes="Ja", no="Nee", open="Openen",
    cancel="Annuleren", close="Sluiten", save="Opslaan",
    search="Zoeken", settings="Instellingen", about="Over Aura",
    applications="Apps", hello="Hallo", help="Help")
add("pl", 0, name="Aura OS", yes="Tak", no="Nie", open="Otwórz",
    cancel="Anuluj", close="Zamknij", save="Zapisz",
    search="Szukaj", settings="Ustawienia", about="O Aurze",
    applications="Aplikacje", hello="Cześć", help="Pomoc")
add("sv", 0, name="Aura OS", yes="Ja", no="Nej", open="Öppna",
    cancel="Avbryt", close="Stäng", save="Spara", search="Sök",
    settings="Inställningar", about="Om Aura",
    applications="Program", hello="Hej", help="Hjälp")
add("da", 0, name="Aura OS", yes="Ja", no="Nej", open="Åbn",
    cancel="Annuller", close="Luk", save="Gem", search="Søg",
    settings="Indstillinger", about="Om Aura",
    applications="Apps", hello="Hej", help="Hjælp")
add("no", 0, name="Aura OS", yes="Ja", no="Nei", open="Åpne",
    cancel="Avbryt", close="Lukk", save="Lagre", search="Søk",
    settings="Innstillinger", about="Om Aura",
    applications="Apper", hello="Hei", help="Hjelp")
add("fi", 0, name="Aura OS", yes="Kyllä", no="Ei", open="Avaa",
    cancel="Peruuta", close="Sulje", save="Tallenna", search="Hae",
    settings="Asetukset", about="Tietoja Aurasta",
    applications="Sovellukset", hello="Hei", help="Ohje")
add("cs", 0, name="Aura OS", yes="Ano", no="Ne", open="Otevřít",
    cancel="Zrušit", close="Zavřít", save="Uložit",
    search="Hledat", settings="Nastavení", about="O Auře",
    applications="Aplikace", hello="Ahoj", help="Nápověda")
add("hu", 0, name="Aura OS", yes="Igen", no="Nem", open="Megnyitás",
    cancel="Mégse", close="Bezárás", save="Mentés", search="Keresés",
    settings="Beállítások", about="Az Aura névjegye",
    applications="Alkalmazások", hello="Szia", help="Súgó")
add("ro", 0, name="Aura OS", yes="Da", no="Nu", open="Deschide",
    cancel="Anulează", close="Închide", save="Salvează",
    search="Caută", settings="Setări", about="Despre Aura",
    applications="Aplicații", hello="Bună", help="Ajutor")
add("el", 0, name="Aura OS", yes="Ναι", no="Όχι", open="Άνοιγμα",
    cancel="Ακύρωση", close="Κλείσιμο", save="Αποθήκευση",
    search="Αναζήτηση", settings="Ρυθμίσεις", about="Σχετικά με το Aura",
    applications="Εφαρμογές", hello="Γεια", help="Βοήθεια")
add("he", 1, name="Aura OS", yes="כן", no="לא", open="פתח",
    cancel="בטל", close="סגור", save="שמור", search="חיפוש",
    settings="הגדרות", about="אודות Aura",
    applications="יישומים", hello="שלום", help="עזרה")
add("th", 0, name="Aura OS", yes="ใช่", no="ไม่", open="เปิด",
    cancel="ยกเลิก", close="ปิด", save="บันทึก", search="ค้นหา",
    settings="การตั้งค่า", about="เกี่ยวกับ Aura",
    applications="แอปพลิเคชัน", hello="สวัสดี", help="ช่วยเหลือ")
add("vi", 0, name="Aura OS", yes="Có", no="Không", open="Mở",
    cancel="Hủy", close="Đóng", save="Lưu", search="Tìm kiếm",
    settings="Cài đặt", about="Giới thiệu về Aura",
    applications="Ứng dụng", hello="Xin chào", help="Trợ giúp")
add("id", 0, name="Aura OS", yes="Ya", no="Tidak", open="Buka",
    cancel="Batal", close="Tutup", save="Simpan", search="Cari",
    settings="Pengaturan", about="Tentang Aura",
    applications="Aplikasi", hello="Halo", help="Bantuan")
add("ms", 0, name="Aura OS", yes="Ya", no="Tidak", open="Buka",
    cancel="Batal", close="Tutup", save="Simpan", search="Cari",
    settings="Tetapan", about="Perihal Aura",
    applications="Aplikasi", hello="Helo", help="Bantuan")
add("uk", 0, name="Аура ОС", yes="Так", no="Ні", open="Відкрити",
    cancel="Скасувати", close="Закрити", save="Зберегти",
    search="Пошук", settings="Налаштування", about="Про Aura",
    applications="Програми", hello="Привіт", help="Довідка")
add("bg", 0, name="Aura OS", yes="Да", no="Не", open="Отвори",
    cancel="Отказ", close="Затвори", save="Запази",
    search="Търсене", settings="Настройки", about="За Aura",
    applications="Приложения", hello="Здравей", help="Помощ")
add("sk", 0, name="Aura OS", yes="Áno", no="Nie", open="Otvoriť",
    cancel="Zrušiť", close="Zavrieť", save="Uložiť",
    search="Hľadať", settings="Nastavenia", about="O Aure",
    applications="Aplikácie", hello="Ahoj", help="Pomocník")
add("sl", 0, name="Aura OS", yes="Da", no="Ne", open="Odpri",
    cancel="Prekliči", close="Zapri", save="Shrani", search="Išči",
    settings="Nastavitve", about="O Auri",
    applications="Aplikacije", hello="Živjo", help="Pomoč")
add("hr", 0, name="Aura OS", yes="Da", no="Ne", open="Otvori",
    cancel="Odustani", close="Zatvori", save="Spremi",
    search="Traži", settings="Postavke", about="O Auri",
    applications="Aplikacije", hello="Bok", help="Pomoć")
add("sr", 0, name="Aura OS", yes="Да", no="Не", open="Отвори",
    cancel="Откажи", close="Затвори", save="Сачувај",
    search="Претрага", settings="Подешавања", about="О Аури",
    applications="Апликације", hello="Здраво", help="Помоћ")
add("lt", 0, name="Aura OS", yes="Taip", no="Ne", open="Atidaryti",
    cancel="Atšaukti", close="Uždaryti", save="Išsaugoti",
    search="Ieškoti", settings="Nustatymai", about="Apie Aurą",
    applications="Programos", hello="Sveiki", help="Žinynas")
add("lv", 0, name="Aura OS", yes="Jā", no="Nē", open="Atvērt",
    cancel="Atcelt", close="Aizvērt", save="Saglabāt",
    search="Meklēt", settings="Iestatījumi", about="Par Aura",
    applications="Lietotnes", hello="Sveiki", help="Palīdzība")
add("et", 0, name="Aura OS", yes="Jah", no="Ei", open="Ava",
    cancel="Tühista", close="Sulge", save="Salvesta",
    search="Otsi", settings="Seaded", about="Aura teave",
    applications="Rakendused", hello="Tere", help="Abi")
add("ca", 0, name="Aura OS", yes="Sí", no="No", open="Obre",
    cancel="Cancel·la", close="Tanca", save="Desa",
    search="Cerca", settings="Configuració", about="Sobre l'Aura",
    applications="Aplicacions", hello="Hola", help="Ajuda")
add("eu", 0, name="Aura OS", yes="Bai", no="Ez", open="Ireki",
    cancel="Utzi", close="Itxi", save="Gorde", search="Bilatu",
    settings="Ezarpenak", about="Aura-ri buruz",
    applications="Aplikazioak", hello="Kaixo", help="Laguntza")
add("gl", 0, name="Aura OS", yes="Si", no="Non", open="Abrir",
    cancel="Cancelar", close="Pechar", save="Gardar",
    search="Buscar", settings="Axustes", about="Sobre Aura",
    applications="Aplicacións", hello="Ola", help="Axuda")
add("af", 0, name="Aura OS", yes="Ja", no="Nee", open="Maak oop",
    cancel="Kanselleer", close="Maak toe", save="Stoor",
    search="Soek", settings="Instellings", about="Oor Aura",
    applications="Toepassings", hello="Hallo", help="Hulp")
add("sw", 0, name="Aura OS", yes="Ndiyo", no="Hapana", open="Fungua",
    cancel="Ghairi", close="Funga", save="Hifadhi", search="Tafuta",
    settings="Mipangilio", about="Kuhusu Aura",
    applications="Programu", hello="Habari", help="Msaada")
add("am", 0, name="Aura OS", yes="አዎ", no="አይ", open="ክፈት",
    cancel="ሰርዝ", close="ዝጋ", save="አስቀምጥ", search="ፈልግ",
    settings="ቅንብሮች", about="ስለ Aura",
    applications="መተግበሪያዎች", hello="ሰላም", help="እገዛ")

HEADER = """# Aura OS — {lang} catalog (auto-generated, community-review starting point)
# Language: {name} — RTL: {rtl}
name={name}
"""

def main():
    os.makedirs(OUT, exist_ok=True)
    for code, (rtl, kv) in sorted(L.items()):
        with open(os.path.join(OUT, code + ".txt"), "w", encoding="utf-8") as f:
            f.write(HEADER.format(lang=code, name=kv["name"], rtl=rtl))
            for k, v in kv.items():
                if k == "name":
                    continue
                f.write(f"{k}={v}\n")
    readme = os.path.join(OUT, "README.txt")
    with open(readme, "w") as f:
        f.write("""# Aura OS — i18n catalogs (45 languages)

Format: key=value per line (UTF-8). The l10n framework
(aura-ui/l10n.c) loads <lang>.txt with English fallback, selects the
espeak-ng voice, and right-aligns RTL languages (ar/ur/fa/he).

These are machine-generated starting points from the tools/gen-i18n.py
translation table — native speakers should review and extend each file
(community contribution path). Full script glyph rendering (Arabic,
CJK, Indic, Ethiopic, ...) lands with the embedded-font upgrade
(proposal #22); the catalogs already carry the correct strings.

Regenerate:  python3 tools/gen-i18n.py
""")
    print(f"generated {len(L)} catalogs in {OUT}")

if __name__ == "__main__":
    main()
