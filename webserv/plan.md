# Webserv – plán


## 1. Principy

### Data napřed

Návrh začíná daty, ne třídami. Nejdřív si ujasníme, jaká data existují, kdy vznikají, kdo je zapisuje, kdo je čte a jak dlouho žijí. Kód je pak jen sled transformací nad nimi. Když nevíme, jak něco udělat, ptáme se nejdřív, jaká data k tomu potřebujeme a kde leží.

### ROM a RAM

Stejně jako v cub3D dělíme data podle toho, jestli se za běhu mění.

- **ROM** je všechno, co je známé při startu: servery, adresy, limity, routy a error pages (jejich obsah se načte rovnou při startu).
  - Postaví se jednou z configu, jednou se zvaliduje a dál je jen ke čtení. Runtime už nic znovu nekontroluje.
  - Je plochá: pole a indexy místo stromu ukazatelů.
  - Je připravená na dotazy, které se za běhu opravdu dělají. Routy jednoho serveru leží vedle sebe a jsou seřazené tak, že první shoda je zároveň nejdelší prefix.
- **RAM** je to, co se za běhu mění: spojení a jejich stav, buffery, běžící CGI a v bonusu sessions.
  - Spojení žijí v poolu s pevnou kapacitou, který se alokuje při startu. Spojení je index slotu, ne objekt s vlastní správou životnosti.
- **Odvozená data se neukládají.** Množina fd pro poll se každý tick znovu spočítá ze stavu spojení. Jediným zdrojem pravdy je stav, takže poll nikdy nehlídá něco jiného, než si stav myslí. Ruční zapínání a vypínání zápisu, jak to dělají některé knihovny, je klasický zdroj chyb.

### Transformace místo objektů

Zpracování requestu je řetěz kroků:

> bajty → request → rozhodnutí, kam request patří → odpověď nebo CGI job → bajty

Každý krok je funkcí svých vstupních dat a ROM, bez skrytého stavu. Proto jde každý krok testovat zvlášť.

### Sans-I/O

Syscally na socketech, pipách a procesech dělá jediná vrstva: event loop, listenery a spouštění CGI. Všechno ostatní jen zpracovává data.

Stavový automat spojení nezná žádný fd. Dostává výsledky syscallů: co přišlo, kolik se odeslalo a kolik je hodin. Odpovídá tím, co chce dál: číst, psát, spustit CGI nebo zavřít.

Hranici jde hlídat grepem: socketové, pollové a procesové hlavičky se smí objevit jen v I/O vrstvě.

### Parsovat jednou, na hranici

Data se validují a převádějí do typované podoby tam, kde do programu vstupují:

- config při startu,
- request při zpracování hlavičky (délka body, chunked, keep-alive, host…).

Vnitřní bloky jim pak věří a nic neparsují znovu.

### Mechanical sympathy

U webservu je úzkým hrdlem počet syscallů a kopírování, ne cache. Platí proto:

- Na jednu událost z pollu připadá jeden syscall.
- Celý loop má jeden sdílený přijímací buffer. Do spojení se kopíruje jen to, co opravdu přišlo.
- Z bufferů se neodmazává zepředu, jen se posouvá offset.
- Spojení mají pevný pool, žádná alokace na každé nové spojení.

### Nezávislost a mocky

Bloky spolu mluví jen přes domluvená data: ROM, request, odpověď, CGI job a události spojení. Když blok potřebuje jiný blok, který ještě není hotový, použije triviální náhradu:

- natvrdo zadanou ROM,
- aplikaci, která vrací pevnou odpověď,
- spojení, které jen čeká na prázdný řádek a odpoví.

Díky tomu můžou všechny bloky začít hned.

---

## 2. Tok dat

```
config ──► Config ──► ROM  (čtou ji všichni)

klient ──bajty──► Spojení ──► Request parser ──► request ──► Aplikace (router → handler)
  ▲                  │                                              │
  └─────bajty─────── odpověď ◄──────────────────────────────────────┤
                     ▲                                              │ CGI job
                     └── CGI protokol ◄── výstup ◄── CGI procesy ◄──┘

Všechny syscally dělá Event loop. Spojení je jen stavový automat.
```

---

## 3. Data

Tohle je jádro návrhu. Přesnou podobu dat domluvíme ve fázi 0.

| Data | Kdy vzniká | Kdo zapisuje | Kdo čte | Jak dlouho žije |
|---|---|---|---|---|
| **ROM**: servery, adresy, limity, routy, error pages | při startu | Config | všichni | celý běh |
| **Request**: metoda, cesta, query, hlavičky, předparsované hodnoty, odchunkované body | hlavička po přijetí hlavičky, body po přijetí body | Request parser | Spojení, Router, handlery, CGI protokol | jeden request |
| **Rozhodnutí routeru**: route, cesta na disku, druh akce | po requestu | Router | Aplikace, handlery, CGI protokol | jeden request |
| **Odpověď**: status, hlavičky, body, keep-alive | po zpracování | handlery, CGI protokol, chybové odpovědi | Spojení (převod na bajty) | do odeslání |
| **CGI job**: co spustit, prostředí, adresář, vstup | když request vede na CGI | CGI protokol | CGI procesy | do konce CGI |
| **Stav spojení**: stav automatu, poslední aktivita, server, buffery, stav parseru | při accept | Spojení | Event loop | do zavření |
| **Běžící CGI**: proces a jeho pipy | při spuštění | CGI procesy | Event loop | do úklidu procesu |
| **Sessions** (bonus) | první request bez platné cookie | Sessions | Aplikace | do expirace |

---

## 4. Bloky

### Přehled

| # | Blok | Vrstva | Závisí na | Etapa | Vlastník |
|---|---|---|---|---|---|
| 1 | Config → ROM | transformace | – | 1 | |
| 2 | Chunked dekodér | transformace | – | 1 | |
| 3 | Request parser | transformace | 2 | 2 | |
| 4 | Router | transformace | – | 1 | |
| 5 | Multipart | transformace | – | 1 | |
| 6 | Odpovědi | transformace | – | 1 | |
| 7 | Autoindex | transformace | – | 1 | |
| 8 | CGI protokol | transformace | – | 1 | |
| 9 | Handlery | disk | 4, 5, 6, 7 | 2 | |
| 10 | Aplikace | lepidlo | 4, 6, 8, 9 | 2 | |
| 11 | Spojení | stav | 3, 6, 8, aplikace (mock) | 2 | |
| 12 | Listenery | syscally | – | 1 | |
| 13 | CGI procesy | syscally | – | 1 | |
| 14 | Event loop | syscally | 11, 12, 13 | 1 (kostra s mocky), 2 | |
| 15 | Sessions | bonus | – | 6 | |
| 16 | Více typů CGI | bonus | 1, 8 | 6 | |
| 17 | Virtual hosts | volitelné | 1, 4, 12 | 6 | |

**Lze začít hned:** 1, 2, 4, 5, 6, 7, 8, 12 a 13. S mocky můžou hned začít i 11 a 14.

### Vrstva 1: čisté transformace (bez fd a bez disku)

#### 1. Config → ROM

- **Účel:** z textu configu postavit ROM. Postup: rozdělit text na tokeny → rozparsovat bloky serverů a rout → doplnit defaulty a normalizovat (převést velikosti, seřadit routy) → zvalidovat.
- **Co musí umět vyjádřit** (zadání IV.3):
  - dvojice interface:port, error pages a limit body,
  - pro každou routu: povolené metody, redirect, adresář, autoindex, index, upload a místo jeho uložení, CGI podle přípony.
  - Syntaxi inspirovanou nginx domluvíme ve fázi 0.
- **Adresář routy se chová jako nginx `alias`, ne jako `root`:** prefix routy se odřízne (viz příklad `/kapouet` → `/tmp/www` v zadání). Pozor na to při porovnávání s nginx.
- **Chybný config znamená, že server nenastartuje.** Hláška obsahuje číslo řádku. Sem patří i:
  - kolize adres (`0.0.0.0:8080` a `127.0.0.1:8080` nejdou nabindovat obě),
  - chybějící soubory error pages.
- **Test:** text configu → očekávaná ROM. Nevalidní config → chyba se správným číslem řádku.

#### 2. Chunked dekodér

- **Účel:** z chunked body udělat obyčejné body. Zadání to vyžaduje, protože CGI čeká na konci body EOF, ne chunky.
- **Test:** krmení po bytech, rozšíření chunků, trailery, nevalidní délky.

#### 3. Request parser

- **Účel:** z přijatých bajtů postavit request.
- **Buffer patří spojení.** Parser pracuje nad ním a vrací, kolik bajtů spotřeboval (podle vzoru z Beastu). Další pipelinovaný request tak prostě zůstane v bufferu.
- **Hlavičku zpracuje najednou, až je celá.** Pamatuje si, kde hledání jejího konce skončilo, takže když data chodí po bytech, nehledá pořád od začátku.
- **Při zpracování hlavičky převede důležité hodnoty do typované podoby:** host, délka a typ body, chunked, keep-alive a žádost o `100 Continue`. Syrové hlavičky zůstanou kvůli CGI.
- **Chyby vrací rovnou jako HTTP status:** 400, 413, 414, 431, 501, 505. Limit body se kontroluje už podle hlavičky, ne až po přečtení body.
- **Keep-alive:** u HTTP/1.1 je výchozí hodnota ano, u HTTP/1.0 ne. Hlavička `Connection` výchozí hodnotu přebije.
- **Test:**
  - Každý request rozříznout v každém offsetu i poslat po bytech. Výsledek musí vyjít vždy stejně.
  - Dva requesty v jednom bufferu.
  - Každý chybový kód.
  - Náhodné bajty parser neshodí.

#### 4. Router

- **Účel:** rozhodnout, kam request patří. Výsledkem je route, cesta na disku a druh akce: statický soubor, upload, delete, CGI, redirect nebo chyba.
- **Cesta se normalizuje** (`.` a `..`) a výsledek nesmí opustit adresář routy. Nestačí jen hledat `..`, protože `/a..b` je platné jméno souboru.
- **Prefix se porovnává po segmentech:** `/kapouet` nesmí chytit `/kapouetx`. Vyhrává nejdelší prefix.
- **Na disk nesahá.**
- **Test:** tabulka `(url, metoda) → (route, cesta, akce)`, včetně příkladu ze zadání.

#### 5. Multipart

- **Účel:** rozebrat body odeslané z HTML formuláře na jednotlivé části (soubory). Body je v paměti celé, takže stačí jednoduchý parser.
- **Test:** requesty uložené z curl a z prohlížeče, binární data, víc souborů naráz, chybějící boundary.

#### 6. Odpovědi

- **Účel:**
  - status a reason phrase,
  - MIME typy,
  - error pages (z ROM, jinak vestavěné),
  - převod odpovědi na bajty včetně `Content-Length` a `Connection`.
- Blok je čistý, protože obsah error pages už leží v ROM.
- **Test:** porovnání s očekávanými řetězci.

#### 7. Autoindex

- **Účel:** z výpisu adresáře vyrobit HTML stránku. Jména souborů se escapují.
- **Test:** očekávané HTML, jména se speciálními znaky.

#### 8. CGI protokol

- **Účel:** překládat mezi HTTP a CGI oběma směry.
  - Z requestu a rozhodnutí routeru udělá CGI job: co spustit, proměnné prostředí, pracovní adresář a vstup.
  - Z výstupu CGI udělá odpověď.
- **Prostředí:** CGI musí mít k dispozici celý request (zadání). Patří sem:
  - metoda, query, typ body a jeho délka (u chunked requestu délka už odchunkovaného body),
  - cesta ke skriptu a `PATH_INFO`,
  - všechny hlavičky jako `HTTP_*`,
  - `REDIRECT_STATUS` (bez něj `php-cgi` odmítne běžet).
- **Pravidla ze zadání:** CGI běží v adresáři skriptu a výstup bez `Content-Length` končí EOF.
- **Status odpovědi** určují hlavičky `Status` a `Location` ve výstupu CGI.
- **Test:** request → očekávané prostředí. Ručně napsané výstupy CGI → očekávaná odpověď.

### Vrstva 2: disk

#### 9. Handlery

- **Účel:**
  - **statický obsah:** soubor, index, autoindex, 403, 404,
  - **upload:** uložit soubory do adresáře pro upload a vrátit 201,
  - **delete:** 204, případně 404 nebo 403.
- **Adresář bez lomítka na konci** se přesměruje na verzi s lomítkem. Jinak se rozbijí relativní odkazy.
- **Jména nahraných souborů se sanitizují.**
- Disk je z pollu vyjmutý, takže se soubory čtou a zapisují přímo.
- **Test:** připravený testovací adresář se soubory bez práv a s adresáři s indexem i bez něj.

#### 10. Aplikace

- **Účel:** lepidlo. Request jde přes router a podle rozhodnutí skončí v handleru, jako CGI job, jako redirect, nebo jako chybová odpověď. Je to jediné místo, kde se skládá logika.
- **Tady se mockuje.** Spojení i event loop volají aplikaci přes jedno rozhraní. Díky tomu jde:
  - síť testovat s falešnou aplikací,
  - logiku testovat úplně bez sítě přes malý driver, který čte request ze stdin a odpověď píše na stdout.
- **Test:** uložené requesty → očekávané odpovědi. Porovnání s nginx.

### Vrstva 3: stav spojení

#### 11. Spojení

- **Účel:** stavový automat jednoho spojení, bez syscallů.
  - **Vstupy:** přijatá data, kolik se odeslalo, data od CGI, konec CGI a aktuální čas.
  - **Výstup:** co chce dál, tedy číst, psát, spustit nebo zabít CGI, polozavřít, nebo zavřít.
- **Stavy zhruba:** čtení requestu → zpracování (případně CGI) → odesílání. Pak buď znovu čtení (keep-alive), nebo dojezd a zavření.
- **`100 Continue`:** pošle se po zpracované hlavičce, když o něj klient žádá. Limit body se kontroluje dřív, takže na moc velký upload odejde rovnou 413 (podle vzoru z Drogonu). Bez `100 Continue` curl u většího body čeká sekundu.
- **Dojezd (linger):** po odpovědi, za kterou se spojení zavírá, se nejdřív polozavře zápis, chvíli se čte a zahazuje a teprve pak se zavře. Bez toho `close` s nepřečtenými daty pošle RST a klient odpověď neuvidí. Typicky jde o 413 na velký upload.
- **Timeouty**, protože request nesmí viset donekonečna (zadání):
  - pomalý request → 408,
  - nečinné keep-alive spojení → zavřít,
  - CGI běží moc dlouho → zabít a vrátit 504,
  - dojezd trvá moc dlouho → zavřít.
- **Klient se odpojí během CGI** → CGI se zabije.
- **Test** s falešnou aplikací a falešným časem, bez socketu:
  - přijde půlka hlavičky a uplyne čas → 408,
  - dva requesty za sebou,
  - odesílání po kouscích,
  - `100 Continue` i 413,
  - dojezd,
  - celý průběh CGI.

### Vrstva 4: syscally (jediné místo, kde se dá dostat 0)

#### 12. Listenery

- **Účel:** podle ROM otevřít naslouchající sockety na všech adresách, v non-blocking režimu.
- **Test:** spustit server a ověřit `ss -ltn` a `nc`. Obsazený port musí skončit čistou chybou.

#### 13. CGI procesy

- **Účel:**
  - spustit CGI job: pipy, fork, přesměrování stdin a stdout, změna adresáře, exec,
  - zabít ho,
  - uklidit ho přes `waitpid` bez blokování.
- **V childu se zavřou fd, které CGI nepatří** (listenery, ostatní klienti).
- **Po zapsání celého body se vstup CGI zavře**, aby CGI dostalo EOF (zadání). U prázdného body se zavře hned, jinak CGI čeká navždy.
- **Test** s vlastním malým poll loopem v testu: echo přes `cat`, nekonečná smyčka → kill, neexistující interpret.

#### 14. Event loop

- **Účel:** jeden poll pro všechno: listenery, klienty i pipy CGI. Každý tick:
  1. spočítat množinu fd ze stavu spojení,
  2. zavolat poll,
  3. na každou připravenou událost udělat přesně jeden syscall a výsledek předat spojení,
  4. provést, co spojení chtějí: spustit nebo zabít CGI, polozavřít, zavřít,
  5. zkontrolovat timeouty,
  6. uklidit skončená CGI.
- **Zavírá se až na konci ticku.** V jednom ticku se tak nikdy nepoužije fd, který mezitím někdo zavřel.
- **Konec CGI se může ohlásit jen jako `POLLHUP` bez `POLLIN`.** I to znamená EOF, jinak spojení visí až do timeoutu.
- **Když je pool plný,** nové spojení se hned zavře, ať klient nevisí.
- **Test:**
  - Falešná aplikace umí vrátit pevnou odpověď, obří odpověď, CGI přes `cat` a CGI, které visí.
  - Nástroje: curl, `nc` po bytech, odpojování uprostřed, stress test, valgrind se sledováním fd.

### Bonus

#### 15. Sessions

- **Účel:** cookies a sessions (zadání VI).
  - Úložiště sessions je v RAM a aplikace se k němu dostane přes svůj kontext.
  - Request bez platné cookie dostane novou session s novým ID a `Set-Cookie`. Drogon u neznámé cookie převezme ID od klienta, my vydáme nové.
  - Sessions expirují.
- **Cookies jdou ukázat i přes CGI.** Stačí, že CGI protokol předá cookie jako `HTTP_COOKIE` a propustí `Set-Cookie`.
- **Demo:** počítadlo návštěv nebo uložené jméno, které vydrží reload.
- **Test:** bez cookie → nová session. S platnou cookie → stejná session. Po expiraci → nová session.

#### 16. Více typů CGI

ROM už mapuje příponu na interpret, takže jde hlavně o config a demo. Ideálně Python + PHP, pokud je `php-cgi` na školních strojích. Jinak shell nebo Perl.

#### 17. Virtual hosts (volitelné, nad rámec zadání)

Výběr serveru podle hlavičky `Host` mezi servery na stejné adrese. Jen když zbude čas.

---

## 5. Pokrytí zadání

| Požadavek ze zadání | Bloky |
|---|---|
| config z argumentu nebo z default cesty | 1 |
| víc dvojic interface:port, různý obsah na různých portech | 1, 12 |
| non-blocking, jeden poll pro všechno, čtení i zápis v jednom pollu | 12, 13, 14 |
| read/write jen po pollu, žádné errno | 13, 14 |
| request nikdy nevisí, správně obsloužit odpojení klientů | 11, 13, 14 |
| přesné status kódy | 3, 4, 6, 9 |
| default i vlastní error pages | 1, 6 |
| statický web, index, autoindex | 4, 7, 9 |
| upload souborů a místo uložení | 4, 5, 9 |
| GET, POST, DELETE, povolené metody pro každou routu | 3, 4, 9 |
| HTTP redirect | 4, 10 |
| limit velikosti body | 1, 3 |
| odchunkovat request, CGI dostane EOF | 2, 13 |
| celý request dostupný pro CGI, správný adresář, výstup bez Content-Length | 8, 13 |
| fork jen pro CGI | 13 |
| kompatibilita s prohlížečem, porovnání s nginx | 10, e2e testy |
| stress test | 14, etapa 5 |
| configy a demo soubory pro obhajobu, README | etapa 7 |
| bonus: cookies a sessions | 8, 15 |
| bonus: víc typů CGI | 16 |

---

## 6. Etapy

### Etapa 0: datový návrh (spolu)

- Domluvit data ze [sekce 3](#3-data): co přesně je v ROM, v requestu, v odpovědi, v CGI jobu a ve stavu spojení, a jaké události si spojení vyměňuje s event loopem.
- Domluvit syntaxi configu.
- Až z toho vyplyne struktura repozitáře, rozhraní bloků a build.
- Rozebrat si bloky.

**Hotovo, když:** oba umíme popsat data, která tečou mezi bloky, a víme, kdo co dělá.

### Etapa 1: listy (paralelně)

- Bloky 1, 2, 4, 5, 6, 7, 8, 12 a 13.
- Kostra event loopu s mock spojením a natvrdo zadanou ROM: víc portů, accept, čtení, zápis, zavření.

**Hotovo, když:** každý blok má zelené testy včetně chybových stavů a kostra odpovídá curlu na dvou portech.

### Etapa 2: skládání

- Request parser, handlery a aplikace.
- Driver bez sítě (stdin → aplikace → stdout).
- Spojení s falešnou aplikací a falešným časem.
- Event loop nad skutečným spojením, zatím s falešnou aplikací.

**Hotovo, když:** driver vrací správné odpovědi na uložené requesty a server s falešnou aplikací přežije stress test s odpojováním i obří odpověď.

### Etapa 3: integrace, statický web

- Vše dohromady: config z argumentu nebo z default cesty, ignorovat `SIGPIPE`.
- End-to-end: GET, upload, delete, redirect, autoindex, error pages.
- E2e testy v Pythonu.

**Hotovo, když:**
- v prohlížeči jde projít web na dvou portech s různým obsahem,
- jde nahrát soubor přes formulář a smazat ho,
- e2e testy jsou zelené.

### Etapa 4: CGI end-to-end

- Spuštění CGI, vstup a výstup CGI přes poll, EOF, úklid procesu.
- Timeout → 504, odpojení klienta → kill.
- Chunked POST na CGI.

**Hotovo, když:**
- GET i POST na CGI fungují z prohlížeče,
- funguje chunked upload na CGI,
- nekonečná smyčka v CGI skončí 504 a server mezitím obsluhuje ostatní,
- nezůstávají zombie procesy.

### Etapa 5: odolnost

- siege s dostupností aspoň 99,5 % (obvyklá laťka při obhajobě, v zadání to není).
- Stress test s odpojováním uprostřed requestu i odpovědi.
- Pomalý klient → 408 a ostatní klienti se dál obsluhují.
- Obří body → 413 a klient ji opravdu uvidí (žádný „connection reset“).
- Fuzz parserů náhodnými bajty.
- valgrind: žádné leaky ani neuzavřené fd.
- Tester z intry.
- Porovnání status kódů a hlaviček s nginx.

**Hotovo, když:** všechno projde dvakrát po sobě na čistém buildu.

### Etapa 6: bonus

V tomhle pořadí:

1. cookies přes CGI,
2. sessions,
3. druhý typ CGI,
4. volitelně virtual hosts.

**Hotovo, když:** demo funguje v prohlížeči, session vydrží reload a po vypršení se vytvoří nová.

### Etapa 7: odevzdání

- README v kořeni odevzdávaného repozitáře podle kapitoly V zadání:
  - anglicky,
  - první řádek kurzívou, přesně větou ze zadání („This project has been created as part of the 42 curriculum by …“),
  - sekce Description, Instructions a Resources včetně popisu, jak se použilo AI,
  - feature list a technická rozhodnutí (DOD, sans-I/O).
- Configy a demo weby, které při obhajobě ukážou každou funkci.
- Projít [pokrytí zadání](#5-pokrytí-zadání) nad čistým klonem repozitáře.

---

## 7. Testování

- **Každý blok zvlášť**, vlastními testy, bez ostatních bloků.
- **Parsery** (config, request, chunked, multipart, výstup CGI) se krmí po bytech a rozříznuté v každém offsetu. Přesně tak data chodí po TCP.
- **Logika bez sítě:** driver stdin → aplikace → stdout.
- **Síť bez logiky:** server s falešnou aplikací.
- **Celek:** e2e testy v Pythonu. Zadání říká netestovat jen jedním programem a psát testy ve vhodném jazyce, třeba v Pythonu.
- **Zátěž:** siege, vlastní stress skript, pomalí klienti.
- **Úklid:** valgrind (leaky i neuzavřené fd) a `ps` na zombie procesy.
- **Reference:** nginx. Pozor na rozdíl mezi `root` a `alias`.

---

## 8. Pasti

**Za tohle je 0 bodů:**

- Číst nebo zapisovat na socket či pipe bez toho, aby poll v tomhle ticku pro daný fd hlásil připravenost. Na jednu událost připadá jeden syscall.
- Řídit se `errno` po read nebo write. Výsledek ≤ 0 při čtení znamená konec, při zápisu < 0 znamená zavřít.
- Mít víc než jeden poll. Listenery, klienti i pipy CGI musí jít přes ten jeden.
- Poll, který nehlídá čtení a zápis současně. U nás jsou v jednom pollu zároveň fd čekající na čtení i fd čekající na zápis, podle stavu spojení. Při obhajobě to umět vysvětlit: kdyby každý fd trvale čekal i na zápis, poll by se vracel pořád a CPU by běželo naprázdno.
- Použít `fork` na cokoli jiného než CGI, nebo spouštět přes `execve` jiný webserver.

**Funkce, které nejsou v povoleném seznamu:**

- `unlink` → nahradit pomocí C++ standardní knihovny.
- `getcwd` a `realpath` → cesty nechat relativní, CGI změní adresář až v childu.
- `time` → vzít čas z C++ standardní knihovny.

**`fcntl`** je povolený jen s `F_SETFL`, `O_NONBLOCK` a `FD_CLOEXEC` (zadání IV.2). `FD_CLOEXEC` se ale správně nastavuje přes `F_SETFD`, které povolené není. Proto `fcntl` použijeme jen na non-blocking a fd, které nepatří CGI, zavřeme v childu ručně.

**Ostatní:**

- Ignorovat `SIGPIPE`, jinak server zabije zápis do socketu odpojeného klienta.
- Path traversal (`/../../etc/passwd`) řeší router.
- curl u většího body posílá `Expect: 100-continue` a sekundu čeká. Řeší to blok Spojení. Současný curl to dělá od 1 MiB (ověřeno na verzi 8.23), práh ale závisí na verzi, takže ho ověřit i na školních strojích.
- `close` s nepřečtenými daty pošle RST. Řeší to dojezd v bloku Spojení.
- Prázdné body pro CGI → hned zavřít vstup.
- Skončená CGI se musí uklidit, jinak zůstanou zombie procesy.
- Soubory se posílají celé z paměti. Pro rozsah projektu to stačí.

---

## 9. Otevřená rozhodnutí

- [ ] přesná podoba dat mezi bloky (etapa 0)
- [ ] syntaxe configu
- [ ] stejný host:port ve dvou serverech: chyba configu, nebo sdílený listener a virtual hosts (blok 17)?
- [ ] hodnoty timeoutů a kapacita poolu spojení
- [ ] je na školních strojích `php-cgi`?
- [ ] berou evaluátoři náhrady z C++ standardní knihovny (čas, mazání souboru, náhodná čísla pro sessions)?
- [ ] `HEAD` a další nepodporované metody: 501, nebo 405?
- [ ] co tester z intry požaduje na config

---

## 10. Inspirace: Beast a Drogon

Obě knihovny jsou v novějším C++ a použít je nesmíme. Pár principů jsme z nich ale převzali.

**Převzato:**

- **Boost.Beast:**
  - parser pracuje nad bufferem volajícího a vrací, kolik bajtů spotřeboval,
  - pamatuje si, kde hledání konce hlavičky skončilo,
  - limity 8 KiB na hlavičky a 1 MB jako výchozí limit body,
  - pravidlo pro keep-alive podle verze a hlavičky `Connection`,
  - statický handler na jednom místě (příklad `http_server_async`).
- **Drogon:**
  - chyba parseru rovnou jako HTTP status,
  - 413 se kontroluje dřív než `100 Continue`,
  - po chybě nejdřív polozavřít, ne rovnou zavřít,
  - po složení cesty ověřit, že leží pod adresářem routy,
  - spojení nad limit hned zavřít,
  - session: request bez cookie dostane nové ID a `Set-Cookie`. Neznámou nebo prošlou cookie Drogon přijme a založí pod ní prázdnou session. My raději vydáme nové ID.
- **Trantor** (event loop pod Drogonem): buffer, ze kterého se čte od posouvaného offsetu, a data se posunou na začátek, jen když dojde místo. Trantor čte do bufferu spojení a přebytek do dočasného bufferu na zásobníku (`readv`), takže buffer spojení může zůstat malý. `readv` povolený není, proto u nás jeden sdílený přijímací buffer pro celý loop.

**Vědomě nebereme**, protože je to školní projekt, ne knihovna:

- asynchronní model, callbacky a více vláken,
- objekty na každý fd s ručním zapínáním a vypínáním zápisu,
- šablony,
- timing wheel na timeouty,
- Range requesty a odpovědi 304,
- frontu na pipelining,
- streamování souborů po kusech,
- Drogonovo vybírání route podle první shody (zadání chce nejdelší prefix porovnaný po segmentech).
