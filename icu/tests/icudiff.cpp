// SPDX-License-Identifier: BSD-2-Clause
// Run once against Apple's libicucore and once against ours, then diff stdout.
// stderr says which image was really loaded.
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include <unicode/ualoc.h>
#include <unicode/uameasureformat.h>
#include <unicode/uatimeunitformat.h>
#include <unicode/uatimezone.h>
#include <unicode/ubidi.h>
#include <unicode/ubrk.h>
#include <unicode/ucal.h>
#include <unicode/uchar.h>
#include <unicode/uclean.h>
#include <unicode/icudataver.h>
#include <unicode/ucnv.h>
#include <unicode/ucol.h>
#include <unicode/ucurr.h>
#include <unicode/udat.h>
#include <unicode/udateintervalformat.h>
#include <unicode/udatpg.h>
#include <unicode/uidna.h>
#include <unicode/ulistformatter.h>
#include <unicode/uloc.h>
#include <unicode/unorm2.h>
#include <unicode/unum.h>
#include <unicode/unumberformatter.h>
#include <unicode/upluralrules.h>
#include <unicode/uregex.h>
#include <unicode/ureldatefmt.h>
#include <unicode/ustring.h>
#include <unicode/putil.h>
#include <unicode/utrans.h>

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static std::string u8(const UChar *s, int32_t n = -1) {
	char b[4096];
	int32_t len = 0;
	UErrorCode e = U_ZERO_ERROR;
	u_strToUTF8(b, sizeof(b), &len, s, n, &e);
	return U_SUCCESS(e) ? std::string(b, len) : std::string("<conv>");
}

struct U {
	UChar s[1024];
	int32_t n;
	explicit U(const char *t) {
		UErrorCode e = U_ZERO_ERROR;
		n = 0;
		u_strFromUTF8(s, 1024, &n, t, -1, &e);
	}
};

static void out(const char *tag, const char *loc, const UChar *s, int32_t n, UErrorCode e) {
	printf("%s %s %d %s\n", tag, loc, (int)e, U_SUCCESS(e) ? u8(s, n).c_str() : "-");
}

static const char *const locales[] = {
	"en_US", "en_GB", "ro_RO", "de_DE", "fr_CA", "es_ES", "it_IT", "pt_BR", "ru_RU", "tr_TR",
	"ar_EG", "he_IL", "fa_IR", "hi_IN", "th_TH", "vi_VN", "ko_KR", "ja_JP", "zh_Hans_CN", "zh_Hant_TW",
	"en_US@calendar=japanese", "en_US@calendar=islamic-umalqura", "he_IL@calendar=hebrew",
	"zh_Hans_CN@calendar=chinese", "en_US@hours=h23", "en_US@rg=gbzzzz",
};

static const UDate when = 1796039999123.0; // fixed instant, 2026

static void dates(const char *loc) {
	U zone("Europe/Bucharest");
	for (int style = UDAT_FULL; style <= UDAT_SHORT; style++) {
		UErrorCode e = U_ZERO_ERROR;
		UDateFormat *f = udat_open((UDateFormatStyle)style, (UDateFormatStyle)style, loc, zone.s, zone.n, nullptr, 0, &e);
		UChar r[256];
		int32_t n = U_SUCCESS(e) ? udat_format(f, when, r, 256, nullptr, &e) : 0;
		out("date", loc, r, n, e);
		if (f) udat_close(f);
	}
	static const char *const skeletons[] = {"yMMMd", "yMMMMEEEEd", "Hm", "jm", "jms", "Cm", "MMMd", "yQQQ", "GyMMMd", "vvvv"};
	UErrorCode e = U_ZERO_ERROR;
	UDateTimePatternGenerator *g = udatpg_open(loc, &e);
	for (int i = 0; i < COUNT(skeletons) && U_SUCCESS(e); i++) {
		U sk(skeletons[i]);
		UChar p[256], r[256];
		UErrorCode e2 = U_ZERO_ERROR;
		int32_t n = udatpg_getBestPattern(g, sk.s, sk.n, p, 256, &e2);
		out("skel", loc, p, n, e2);
		UDateFormat *f = udat_open(UDAT_PATTERN, UDAT_PATTERN, loc, zone.s, zone.n, p, n, &e2);
		int32_t m = U_SUCCESS(e2) ? udat_format(f, when, r, 256, nullptr, &e2) : 0;
		out("skelv", loc, r, m, e2);
		if (f) udat_close(f);
		UDateIntervalFormat *iv = udtitvfmt_open(loc, sk.s, sk.n, zone.s, zone.n, &e2);
		m = U_SUCCESS(e2) ? udtitvfmt_format(iv, when, when + 3 * 86400000.0, r, 256, nullptr, &e2) : 0;
		out("interval", loc, r, m, e2);
		if (iv) udtitvfmt_close(iv);
	}
	if (g) udatpg_close(g);
	e = U_ZERO_ERROR;
	UCalendar *c = ucal_open(zone.s, zone.n, loc, UCAL_DEFAULT, &e);
	ucal_setMillis(c, when, &e);
	printf("cal %s %s first=%d min=%d", loc, ucal_getType(c, &e), (int)ucal_getAttribute(c, UCAL_FIRST_DAY_OF_WEEK),
	       (int)ucal_getAttribute(c, UCAL_MINIMAL_DAYS_IN_FIRST_WEEK));
	for (int field = 0; field < UCAL_FIELD_COUNT; field++) printf(" %d", (int)ucal_get(c, (UCalendarDateFields)field, &e));
	printf(" %d\n", (int)e);
	ucal_close(c);
}

static void numbers(const char *loc) {
	static const UNumberFormatStyle styles[] = {UNUM_DECIMAL, UNUM_CURRENCY, UNUM_PERCENT, UNUM_SCIENTIFIC, UNUM_SPELLOUT,
		UNUM_ORDINAL, UNUM_DURATION, UNUM_CURRENCY_ISO, UNUM_CURRENCY_PLURAL, UNUM_CURRENCY_ACCOUNTING, UNUM_NUMBERING_SYSTEM};
	static const double values[] = {0, 1, 2, -1234567.891, 0.000123, 1e15, NAN, INFINITY};
	for (int s = 0; s < COUNT(styles); s++) {
		UErrorCode e = U_ZERO_ERROR;
		UNumberFormat *f = unum_open(styles[s], nullptr, 0, loc, nullptr, &e);
		for (int v = 0; v < COUNT(values); v++) {
			UChar r[256];
			UErrorCode e2 = e;
			int32_t n = U_SUCCESS(e2) ? unum_formatDouble(f, values[v], r, 256, nullptr, &e2) : 0;
			out("num", loc, r, n, e2);
		}
		if (f) unum_close(f);
	}
	static const char *const skeletons[] = {"compact-short", "compact-long", "measure-unit/length-kilometer unit-width-full-name",
		"currency/EUR precision-integer", "percent scale/100 .00", "measure-unit/digital-byte concise-unit/megabyte-per-second"};
	for (int s = 0; s < COUNT(skeletons); s++) {
		U sk(skeletons[s]);
		UErrorCode e = U_ZERO_ERROR;
		UNumberFormatter *f = unumf_openForSkeletonAndLocale(sk.s, sk.n, loc, &e);
		UFormattedNumber *res = unumf_openResult(&e);
		UChar r[256];
		int32_t n = 0;
		if (U_SUCCESS(e)) {
			unumf_formatDouble(f, 1234567.5, res, &e);
			n = unumf_resultToString(res, r, 256, &e);
		}
		out("numf", loc, r, n, e);
		unumf_closeResult(res);
		unumf_close(f);
	}
	UErrorCode e = U_ZERO_ERROR;
	UPluralRules *p = uplrules_open(loc, &e);
	for (double v = 0; v < 30 && U_SUCCESS(e); v += 1) {
		UChar r[32];
		int32_t n = uplrules_select(p, v, r, 32, &e);
		out("plural", loc, r, n, e);
	}
	uplrules_close(p);
	e = U_ZERO_ERROR;
	URelativeDateTimeFormatter *rf = ureldatefmt_open(loc, nullptr, UDAT_STYLE_LONG, UDISPCTX_CAPITALIZATION_NONE, &e);
	for (int unit = UDAT_REL_UNIT_YEAR; unit <= UDAT_REL_UNIT_SECOND && U_SUCCESS(e); unit++) {
		for (double v = -3; v <= 3; v += 1) {
			UChar r[256];
			int32_t n = ureldatefmt_format(rf, v, (URelativeDateTimeUnit)unit, r, 256, &e);
			out("rel", loc, r, n, e);
		}
	}
	ureldatefmt_close(rf);
	e = U_ZERO_ERROR;
	UListFormatter *lf = ulistfmt_open(loc, &e);
	U a("Ana"), b("Ion"), c("Maria");
	const UChar *items[] = {a.s, b.s, c.s};
	int32_t lens[] = {a.n, b.n, c.n};
	UChar r[256];
	int32_t n = U_SUCCESS(e) ? ulistfmt_format(lf, items, lens, 3, r, 256, &e) : 0;
	out("list", loc, r, n, e);
	ulistfmt_close(lf);
}

static void names(const char *loc) {
	static const char *const of[] = {"ro_RO", "en_US", "zh_Hant_HK", "sr_Latn_RS", "ar_SA", "ja_JP"};
	for (int i = 0; i < COUNT(of); i++) {
		UErrorCode e = U_ZERO_ERROR;
		UChar r[256];
		int32_t n = uloc_getDisplayName(of[i], loc, r, 256, &e);
		out("locname", loc, r, n, e);
	}
	static const char *const cur[] = {"USD", "EUR", "RON", "JPY", "CHF", "INR"};
	for (int i = 0; i < COUNT(cur); i++) {
		U iso(cur[i]);
		for (int style = UCURR_SYMBOL_NAME; style <= UCURR_LONG_NAME; style++) {
			UErrorCode e = U_ZERO_ERROR;
			UBool choice = false;
			int32_t n = 0;
			const UChar *s = ucurr_getName(iso.s, loc, (UCurrNameStyle)style, &choice, &n, &e);
			out("cur", loc, s, n, e);
		}
	}
	static const char *const zones[] = {"Europe/Bucharest", "America/Los_Angeles", "Asia/Kolkata", "Australia/Sydney"};
	for (int i = 0; i < COUNT(zones); i++) {
		U z(zones[i]);
		UErrorCode e = U_ZERO_ERROR;
		UTimeZone *tz = uatimezone_open(z.s, z.n, &e);
		for (int t = UTIMEZONE_SHORT; t <= UTIMEZONE_LONG_DST && U_SUCCESS(e); t++) {
			UChar r[256];
			UErrorCode e2 = U_ZERO_ERROR;
			int32_t n = uatimezone_getDisplayName(tz, (UTimeZoneDisplayNameType)t, loc, r, 256, &e2);
			out("tzname", loc, r, n, e2);
		}
		UDate next = 0;
		int32_t raw = 0, dst = 0;
		uatimezone_getTimeZoneTransitionDate(tz, when, UCAL_TZ_TRANSITION_NEXT, &next, &e);
		uatimezone_getOffset(tz, when, false, &raw, &dst, &e);
		printf("tz %s %s %.0f %d %d %d\n", loc, zones[i], next, raw, dst, (int)e);
		uatimezone_close(tz);
	}
}

// The calls that only Apple's ICU has.
static void apple(const char *loc) {
	for (int w = 0; w < UAMEASFMT_WIDTH_COUNT; w++) {
		UErrorCode e = U_ZERO_ERROR;
		UAMeasureFormat *m = uameasfmt_open(loc, (UAMeasureFormatWidth)w, nullptr, &e);
		static const UAMeasureUnit units[] = {UAMEASUNIT_DURATION_HOUR, UAMEASUNIT_LENGTH_KILOMETER,
			UAMEASUNIT_TEMPERATURE_CELSIUS, UAMEASUNIT_DIGITAL_GIGABYTE};
		for (int i = 0; i < COUNT(units) && U_SUCCESS(e); i++) {
			UChar r[256];
			UErrorCode e2 = U_ZERO_ERROR;
			int32_t n = uameasfmt_format(m, 5.5, units[i], r, 256, &e2);
			out("meas", loc, r, n, e2);
			e2 = U_ZERO_ERROR;
			n = uameasfmt_getUnitName(m, units[i], r, 256, &e2);
			out("measname", loc, r, n, e2);
		}
		if (U_SUCCESS(e)) {
			UAMeasure hm[] = {{3, UAMEASUNIT_DURATION_HOUR}, {25, UAMEASUNIT_DURATION_MINUTE}};
			UChar r[256];
			int32_t n = uameasfmt_formatMultiple(m, hm, 2, r, 256, &e);
			out("measmulti", loc, r, n, e);
			uameasfmt_close(m);
		}
	}
	UErrorCode e = U_ZERO_ERROR;
	UATimeUnitFormat *t = uatmufmt_open(loc, UATIMEUNITSTYLE_FULL, &e);
	UChar r[256];
	int32_t n = U_SUCCESS(e) ? uatmufmt_format(t, 42, UATIMEUNITFIELD_MINUTE, r, 256, &e) : 0;
	out("tmu", loc, r, n, e);
	uatmufmt_close(t);
	for (int i = 0; i < UATIMEUNITTIMEPAT_COUNT; i++) {
		e = U_ZERO_ERROR;
		n = uatmufmt_getTimePattern(loc, (UATimeUnitTimePattern)i, r, 256, &e);
		out("tmupat", loc, r, n, e);
	}
	char parent[128] = "";
	e = U_ZERO_ERROR;
	ualoc_getAppleParent(loc, parent, sizeof(parent), &e);
	printf("parent %s %d %s\n", loc, (int)e, parent);
}

static void regions() {
	static const char *const reg[] = {"RO", "US", "CH", "IN", "BE", "CA", "CN", "MD", "001"};
	for (int i = 0; i < COUNT(reg); i++) {
		UALanguageEntry le[64];
		UErrorCode e = U_ZERO_ERROR;
		int32_t n = ualoc_getLanguagesForRegion(reg[i], 0.01, le, 64, &e);
		printf("langs %s %d %d:", reg[i], (int)e, n);
		for (int j = 0; j < n && j < 64; j++) printf(" %s=%.4f/%d", le[j].languageCode, le[j].userFraction, (int)le[j].status);
		printf("\n");
	}
	static const char *const lang[] = {"ro", "en", "de", "fr", "zh", "ar"};
	for (int i = 0; i < COUNT(lang); i++) {
		UARegionEntry re[300];
		UErrorCode e = U_ZERO_ERROR;
		int32_t n = ualoc_getRegionsForLanguage(lang[i], 0.01, re, 300, &e);
		printf("regions %s %d %d:", lang[i], (int)e, n);
		for (int j = 0; j < n && j < 300; j++) printf(" %s=%.4f/%d", re[j].regionCode, re[j].userFraction, (int)re[j].status);
		printf("\n");
	}
	const char *avail[] = {"en", "en-GB", "ro", "fr", "fr-CA", "zh-Hans", "zh-Hant", "es-419", "pt-PT"};
	static const char *const prefs[] = {"en-AU", "ro-MD", "fr-BE", "zh-HK", "es-MX", "pt-AO", "de"};
	for (int i = 0; i < COUNT(prefs); i++) {
		const char *p[] = {prefs[i]};
		const char *use[16];
		UErrorCode e = U_ZERO_ERROR;
		int32_t n = ualoc_localizationsToUse(p, 1, avail, COUNT(avail), use, 16, &e);
		printf("locs %s %d:", prefs[i], (int)e);
		for (int j = 0; j < n; j++) printf(" %s", use[j]);
		printf("\n");
	}
}

static void text() {
	const char *sample = "Ana are mere. Țara mea! สวัสดีชาวโลก 東京都に住んでいます。中华人民共和国 👨‍👩‍👧‍👦🇷🇴 can't 3.14 ICU_78 — مرحبا שלום";
	U s(sample);
	for (int type = UBRK_CHARACTER; type <= UBRK_SENTENCE; type++) {
		for (const char *loc : {"en_US", "ja_JP", "th_TH", "ko_KR", "en_US@lb=strict", "ja_JP@lw=phrase"}) {
			UErrorCode e = U_ZERO_ERROR;
			UBreakIterator *b = ubrk_open((UBreakIteratorType)type, loc, s.s, s.n, &e);
			printf("brk%d %s %d:", type, loc, (int)e);
			for (int32_t p = b ? ubrk_first(b) : UBRK_DONE; p != UBRK_DONE; p = ubrk_next(b)) printf(" %d/%d", p, (int)ubrk_getRuleStatus(b));
			printf("\n");
			ubrk_close(b);
		}
	}
	for (const char *loc : {"en_US", "tr_TR", "lt_LT", "el_GR", "nl_NL"}) {
		U in("IJssel ığİi ΣΟΦΟΣ straße ﬁ");
		UChar r[256];
		UErrorCode e = U_ZERO_ERROR;
		int32_t n = u_strToUpper(r, 256, in.s, in.n, loc, &e);
		out("upper", loc, r, n, e);
		n = u_strToLower(r, 256, in.s, in.n, loc, &e);
		out("lower", loc, r, n, e);
		n = u_strToTitle(r, 256, in.s, in.n, nullptr, loc, &e);
		out("title", loc, r, n, e);
	}
	for (const char *loc : {"root", "ro_RO", "sv_SE", "de_DE@collation=phonebook", "ja_JP", "zh_Hans_CN", "zh_Hans_CN@collation=stroke", "en_US@colNumeric=yes"}) {
		static const char *const w[] = {"zebra", "Zebra", "ăla", "ala", "öl", "oz", "ofel", "file10", "file9", "ß", "ss", "中", "国", "あ", "ア", "_x", "-x", ".x"};
		UErrorCode e = U_ZERO_ERROR;
		UCollator *c = ucol_open(loc, &e);
		for (int i = 0; i < COUNT(w) && c; i++) {
			U a(w[i]);
			uint8_t key[128];
			int32_t n = ucol_getSortKey(c, a.s, a.n, key, sizeof(key));
			printf("sortkey %s %s ", loc, w[i]);
			for (int j = 0; j < n && j < 128; j++) printf("%02x", key[j]);
			printf("\n");
		}
		if (c) ucol_close(c);
	}
	static const char *const forms[] = {"nfc", "nfkc", "nfkc_cf"};
	for (int i = 0; i < 3; i++) {
		U in("e\xCC\x81 ǅ ① ﬃ Å ｶﾞ 가");
		for (int mode = UNORM2_COMPOSE; mode <= UNORM2_DECOMPOSE; mode++) {
			UErrorCode e = U_ZERO_ERROR;
			const UNormalizer2 *n2 = unorm2_getInstance(nullptr, forms[i], (UNormalization2Mode)mode, &e);
			UChar r[256];
			int32_t n = U_SUCCESS(e) ? unorm2_normalize(n2, in.s, in.n, r, 256, &e) : 0;
			out("norm", forms[i], r, n, e);
		}
	}
	{
		U in("abc אבג 123 مرحبا (def)");
		UErrorCode e = U_ZERO_ERROR;
		UBiDi *b = ubidi_open();
		ubidi_setPara(b, in.s, in.n, UBIDI_DEFAULT_LTR, nullptr, &e);
		UChar r[256];
		int32_t n = ubidi_writeReordered(b, r, 256, UBIDI_DO_MIRRORING, &e);
		out("bidi", "auto", r, n, e);
		ubidi_close(b);
	}
	for (const char *id : {"Any-Latin", "Latin-ASCII", "Any-Latin; Latin-ASCII; Lower", "Hiragana-Katakana", "Fullwidth-Halfwidth", "Any-Hex", "Any-Name"}) {
		U i(id), in("Țară ß 東京 Москва Ελλάδα ひら ＡＢ");
		UErrorCode e = U_ZERO_ERROR;
		UTransliterator *t = utrans_openU(i.s, i.n, UTRANS_FORWARD, nullptr, 0, nullptr, &e);
		int32_t len = in.n, limit = in.n;
		if (U_SUCCESS(e)) utrans_transUChars(t, in.s, &len, 1024, 0, &limit, &e);
		out("trans", id, in.s, len, e);
		if (t) utrans_close(t);
	}
	static const char *const re[] = {"\\p{Lu}\\p{Ll}+", "(?i)ICU_(\\d+)", "\\b\\w+\\b", "[[:Emoji_Presentation:]]+", "\\X"};
	for (int i = 0; i < COUNT(re); i++) {
		U p(re[i]);
		UErrorCode e = U_ZERO_ERROR;
		URegularExpression *x = uregex_open(p.s, p.n, 0, nullptr, &e);
		uregex_setText(x, s.s, s.n, &e);
		printf("regex %s:", re[i]);
		while (U_SUCCESS(e) && uregex_findNext(x, &e)) printf(" %d-%d", uregex_start(x, 0, &e), uregex_end(x, 0, &e));
		printf(" %d\n", (int)e);
		uregex_close(x);
	}
	{
		UErrorCode e = U_ZERO_ERROR;
		UIDNA *idna = uidna_openUTS46(UIDNA_NONTRANSITIONAL_TO_ASCII | UIDNA_CHECK_BIDI, &e);
		for (const char *h : {"faß.de", "ȚARĂ.ro", "例え.テスト", "a‍b.com"}) {
			char r[256];
			UIDNAInfo info = UIDNA_INFO_INITIALIZER;
			UErrorCode e2 = U_ZERO_ERROR;
			int32_t n = uidna_nameToASCII_UTF8(idna, h, -1, r, 256, &info, &e2);
			printf("idna %s %d %x %.*s\n", h, (int)e2, info.errors, n, r);
		}
		uidna_close(idna);
	}
}

static void converters() {
	int32_t n = ucnv_countAvailable();
	printf("converters %d\n", n);
	const char *src = "Ana ăîșț Ω 東京 한글 Привет ~\\ € 😀";
	for (int i = 0; i < n; i++) {
		const char *name = ucnv_getAvailableName(i);
		UErrorCode e = U_ZERO_ERROR;
		char r[512];
		int32_t len = ucnv_convert(name, "UTF-8", r, sizeof(r), src, -1, &e);
		printf("cnv %s %d aliases=%d ", name, (int)e, (int)ucnv_countAliases(name, &e));
		for (int j = 0; j < len && j < 512; j++) printf("%02x", (unsigned char)r[j]);
		printf("\n");
	}
}

static void chars() {
	// Every code point: category, script, bidi class, line break, width, emoji.
	unsigned long long h = 1469598103934665603ULL;
	for (UChar32 c = 0; c <= 0x10FFFF; c++) {
		int v[] = {u_charType(c), u_getIntPropertyValue(c, UCHAR_SCRIPT), u_charDirection(c), u_getIntPropertyValue(c, UCHAR_LINE_BREAK),
			u_getIntPropertyValue(c, UCHAR_EAST_ASIAN_WIDTH), u_hasBinaryProperty(c, UCHAR_EMOJI), u_toupper(c), u_tolower(c), u_foldCase(c, 0)};
		for (int x : v) h = (h ^ (unsigned)x) * 1099511628211ULL;
		if ((c & 0xFFFF) == 0xFFFF) printf("chars plane %d %016llx\n", c >> 16, h);
	}
}

int main() {
	Dl_info info;
	if (dladdr((const void *)&u_getVersion, &info)) fprintf(stderr, "libicucore: %s\n", info.dli_fname);
	UErrorCode e = U_ZERO_ERROR;
	u_init(&e);
	UVersionInfo v;
	char vs[U_MAX_VERSION_STRING_LENGTH];
	u_getVersion(v);
	u_versionToString(v, vs);
	printf("init %d icu %s", (int)e, vs);
	u_getUnicodeVersion(v);
	u_versionToString(v, vs);
	printf(" unicode %s", vs);
	u_getDataVersion(v, &e);
	u_versionToString(v, vs);
	printf(" data %s tzdata %s\n", vs, ucal_getTZDataVersion(&e));
	printf("available locales %d\n", uloc_countAvailable());
	uloc_setDefault("en_US", &e);
	for (const char *loc : locales) {
		dates(loc);
		numbers(loc);
		names(loc);
		apple(loc);
	}
	regions();
	text();
	converters();
	chars();
	return 0;
}
