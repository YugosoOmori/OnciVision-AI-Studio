ONCIVISION AI STUDIO v0.5 - OPTIMIZARE PREVIZUALIZARE SI GRUPARE

Modificari fata de v0.4:

1. PREVIZUALIZARE FARA BLOCAREA INTERFETEI
- Decodarea miniaturilor se executa in thread-uri de fundal, nu pe firul interfetei.
- Sunt incarcate maximum 36 de miniaturi pentru grupul selectat.
- Miniaturile sunt redimensionate la 180x125 inainte de afisare.
- Pool-ul foloseste maximum 2 fire pentru a limita consumul de resurse.
- Rezultatele unei selectii vechi sunt ignorate daca utilizatorul a selectat intre timp alt grup.
- Extinderea grupului curent solicita actualizarea previzualizarii.

2. GRUPARE - PROTOTIP CU CENTROID DINAMIC
- In loc sa compare fiecare fotografie numai cu prima fotografie din grup, algoritmul compara cu media descriptorilor grupului.
- Media se actualizeaza pe masura ce sunt adaugate fotografii.
- Scopul este reducerea fragmentarii cauzate de diferente mici de incadrare, pozitie a persoanelor si iluminare.
- Descriptorul ramane bazat pe culorile din marginile imaginii. Nu este inca recunoastere semantica a decorului si poate produce in continuare grupari gresite.

INSTALARE:
1. Dezarhiveaza intr-un folder nou, separat de versiunea curenta.
2. Deschide CMakeLists.txt in Qt Creator.
3. Selecteaza kitul Qt 6.12.1 MSVC2022 64-bit.
4. Alege Build > Rebuild Project.
5. Ruleaza aplicatia si testeaza mai intai pe o copie a unui folder cu fotografii.

TEST RECOMANDAT:
- Incarca acelasi set de 488 de JPG.
- Selecteaza un grup mare (de exemplu 35-60 fotografii) si extinde-l.
- Schimba rapid selectia intre doua grupuri: interfata trebuie sa ramana responsiva.
- Verifica daca fotografiile cu acelasi decor sunt mai putin fragmentate.
- Nu exporta si nu sterge originalele in timpul testului.

LIMITARI SI SIGURANTA:
- Modificarile Clear/Merge/Undo raman in memorie si nu modifica fisierele originale.
- Exportul copiaza fotografiile.
- Gruparea nu este un model AI semantic. Pentru o separare mult mai precisa va fi necesar un descriptor vizual mai puternic (de exemplu embedding ONNX) si un set de fotografii-etalon pentru calibrare.
- Sursa nu a putut fi compilata aici: mediul nu include Qt 6.12.1 si MSVC2022. Este necesar Rebuild in Qt Creator pe calculatorul utilizatorului.
