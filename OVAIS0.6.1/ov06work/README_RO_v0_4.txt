ONCIVISION AI STUDIO v0.4 - NOTE DE VERSIUNE

Pornire:
1. Deschide proiectul CMakeLists.txt în Qt Creator.
2. Selectează kitul Qt 6.12.1 MSVC2022 64-bit (sau un kit Qt 6 compatibil).
3. Configurează proiectul, apoi Build > Rebuild Project.
4. Rulează aplicația.

Funcții adăugate:
- Galerie de miniaturi pentru grupul selectat; sunt încărcate maximum 120 miniaturi simultan pentru a evita blocarea interfeței.
- Dublu-click pe miniatură deschide fotografia originală în aplicația implicită din Windows.
- Butonul DESCHIDE FOTOGRAFIA deschide miniatura selectată.
- CLEAR GROUP mută fotografiile grupului în grupul Neclasificate; nu șterge și nu mută fișierele originale.
- MERGE GROUPS unește grupurile selectate într-un singur grup.
- UNDO anulează ultima modificare manuală de grupare.
- Sensibilitatea are acum slider orizontal: spre dreapta valoarea crește, spre stânga scade. Spinbox-ul numeric este sincronizat cu sliderul.
- Interfața principală este într-un QScrollArea pentru acces la secțiunile de jos fără maximizare.

Siguranță și limitări:
- Operațiile Clear, Merge și Undo modifică numai grupurile din memorie; fotografiile originale nu sunt modificate.
- Exportul copiază fotografiile în foldere noi și păstrează originalele.
- Miniaturile depind de decodoarele Qt instalate. JPG/PNG/TIFF sunt cele mai probabile să funcționeze; Sony ARW poate să nu aibă preview până la integrarea LibRaw.
- Gruparea rămâne experimentală și bazată pe histogramă de culoare în marginile imaginii; nu este încă un model semantic care recunoaște decorul propriu-zis.
- Proiectul nu a putut fi compilat în acest mediu deoarece nu este disponibil kitul Qt/MSVC al utilizatorului. Este necesar Rebuild în Qt Creator.
