# Etapa 1.6.1 – audit Android vývojového prostředí

## Shrnutí

- Větev: `develop`.
- JDK 17, Gradle 8.9, Android SDK, Android NDK, Android CMake 3.22.1, ADB a Gradle Wrapper nejsou v běžném PATH ani v kontrolovaných standardních cestách.
- Je dostupný pouze hostitelský Visual Studio CMake/CTest 4.3.1-msvc1 přes absolutní cestu. Nejde o Android SDK CMake 3.22.1.
- SDK licence nelze zjistit: lokální Android SDK root ani jeho `licenses` adresář nebyl nalezen. Žádné licence nebyly přijaty.
- APK build není z tohoto prostředí připravený. Nic nebylo instalováno ani změněno v projektu.

## Inventář

| Nástroj | Stav | Verze a cesta | Co chybí / výsledek | Je potřeba zásah uživatele? |
|---|---|---|---|---|
| Java/JDK | **MISSING** | `java` ani `javac` nejsou na PATH; `JAVA_HOME` není nastaven v process/user/machine prostředí. Zkontrolované standardní cesty pro Eclipse Adoptium, Microsoft, Oracle/Amazon/Zulu a Android Studio JBR nebyly nalezeny. | JDK 17 a jeho cesta. Verzi nelze získat, protože `java.exe` nebyl nalezen. | **Ano** – nainstalovat JDK 17 z důvěryhodného zdroje, nastavit `JAVA_HOME` a PATH. |
| Gradle | **MISSING** | `gradle` není na PATH; Gradle 8.9 distribuce/cache nebyla nalezena v kontrolovaných cestách. `GRADLE_HOME` a `GRADLE_USER_HOME` nejsou nastaveny. | Gradle 8.9. Projekt nemá wrapper, takže nelze použít `gradlew.bat`. | **Ano** – pro lokální build zpřístupnit Gradle 8.9. |
| Android SDK | **MISSING** | `ANDROID_HOME` a `ANDROID_SDK_ROOT` nejsou nastavené. Nenalezeno v `C:\Users\uzivatel\AppData\Local\Android\Sdk`, `C:\Android\Sdk`, `D:\Android\Sdk` ani v kontrolované standardní Android Studio cestě. | SDK root, Platform 35, Build Tools 34.0.0, Platform Tools/ADB a Command-line Tools/`sdkmanager`. Dostupné platformy nelze vypsat bez SDK rootu. | **Ano** – nainstalovat Android SDK komponenty přes Android Studio SDK Manager nebo oficiální SDK tools. |
| Android NDK | **MISSING** | NDK cesta ani `ANDROID_NDK_HOME` nejsou nastavené; SDK root chybí. | Požadovaná verze projektu `27.0.12077973`. | **Ano** – přidat přes SDK Manager po kontrole licenčních podmínek. |
| Android CMake | **PARTIAL** | Host CMake `4.3.1-msvc1` je na `C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`; host CTest je ve stejném adresáři. Tyto příkazy nejsou na PATH. | Android SDK CMake `3.22.1` chybí. Hostitelský CMake 4.3.1 není náhradou za připnutou Android SDK komponentu. | **Ano** – doinstalovat SDK CMake 3.22.1 přes SDK Manager. |
| ADB | **MISSING** | `adb` není na PATH; SDK Platform Tools nebyly nalezeny. | Nelze provést `adb version` ani zjistit seznam připojených zařízení. Počet zařízení je **neznámý**, nikoli potvrzená nula. | **Ano**, pokud se mají spustit instrumentační testy – zpřístupnit Platform Tools a připojit zařízení nebo spustit emulátor. |
| Gradle Wrapper | **MISSING** | V kořeni projektu chybí `gradlew`, `gradlew.bat`, `gradle/wrapper/gradle-wrapper.jar` i `gradle-wrapper.properties`. | Nelze použít wrapper verze 8.9; lokálně chybí i system Gradle pro jeho vytvoření. | **Ano**, pouze pokud je požadován lokální wrapper build. Alternativně lokální Gradle 8.9; CI v projektu používá Gradle setup action. |
| Android SDK licence | **PARTIAL** | Android SDK root ani `licenses/` adresář nebyl nalezen v kontrolovaných standardních cestách. | Stav přijatých/nepřijatých licencí nelze určit, protože není lokální SDK databáze k přečtení. Toto není důkaz, že licence byly odmítnuty, ani že byly přijaty jinde. | **Ano**, před instalací SDK balíčků musí uživatel licence osobně zkontrolovat a rozhodnout. V tomto auditu nebyly přijaty. |

## Proměnné prostředí

V process, user i machine rozsahu nebyly nastavené:

- `JAVA_HOME`
- `ANDROID_HOME`
- `ANDROID_SDK_ROOT`
- `ANDROID_NDK_HOME`
- `GRADLE_HOME`
- `GRADLE_USER_HOME`

`local.properties` v kořeni projektu chybí. `java`, `javac`, `gradle`, `adb`, `sdkmanager`, `cmake` a `ctest` nebyly nalezeny přes `Get-Command`/PATH. CMake a CTest lze najít pouze na výše uvedené cestě instalace Visual Studia.

## Provedené kontroly

Pouze read-only příkazy a kontroly cest:

```powershell
git branch --show-current
Get-Command java,javac,gradle,adb,sdkmanager,cmake,ctest -ErrorAction SilentlyContinue
where.exe java
where.exe javac
where.exe gradle
where.exe adb
```

Byly také kontrolovány user/machine hodnoty proměnných prostředí, standardní instalační cesty, Gradle 8.9 cache, cesty wrapper souborů a lokální `local.properties`. Nebyl spouštěn `sdkmanager`, protože Android SDK ani `sdkmanager` nejsou dostupné. Nebyl spuštěn žádný příkaz k přijetí licencí.

## Nejkratší bezpečný postup k APK buildu

1. Nainstalovat JDK 17 z oficiálního zdroje a nastavit `JAVA_HOME`/PATH.
2. Nainstalovat stabilní Android Studio z oficiálního webu. V SDK Manageru vybrat Platform 35, Build Tools 34.0.0, Platform Tools, Command-line Tools, NDK 27.0.12077973 a CMake 3.22.1. **Uživatel nejprve osobně zkontroluje příslušné licence**; tento report ani build žádnou licenci nepřijímá.
3. Nastavit `ANDROID_HOME` na SDK root a přidat `$ANDROID_HOME\platform-tools` do PATH. Ověřit `java -version`, `javac -version`, `adb version`, SDK Platform/NDK/CMake cesty.
4. Zpřístupnit přesnou verzi Gradle 8.9 (projekt nemá wrapper) a z kořene projektu spustit:

   ```powershell
   gradle --no-daemon assembleDebug :app:externalNativeBuildDebug
   ```

5. Ověřit vzniklé `app\build\outputs\apk\debug\*.apk` a nativní `.so` pro skutečně sestavené ABI. Poté spustit `:app:testDebugUnitTest`, `:app:lintDebug` a `:app:assembleDebugAndroidTest`. `connectedDebugAndroidTest` vyžaduje dostupné zařízení nebo emulátor.

## Bezpečnostní a pracovní stav

- Nic nebylo nainstalováno.
- Žádná licence nebyla přijata.
- Nebyl změněn zdrojový kód, Gradle/CMake konfigurace ani existující report.
- Nebyly provedeny mazací, resetovací ani obnovovací příkazy.
- Nebyl vytvořen commit ani proveden push.
- Jediným novým souborem této kontroly je `ETAPA_1_6_1_ANDROID_ENVIRONMENT_REPORT.md`.
