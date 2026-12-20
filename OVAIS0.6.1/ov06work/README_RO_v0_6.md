# OnciVision AI Studio – modul de grupare ierarhică v0.6 (experimental)

Această arhivă conține modulul C++ `BackgroundGrouper` pentru următorul pas al algoritmului: grupare în două niveluri, **Încăpere → Decor → Fotografii**.

## Ce s-a schimbat față de v0.5
- Descriptor pe patru regiuni periferice (sus, jos, stânga, dreapta), cu histogramă HSV și statistici simple de structură/margini.
- Regiunile de sus și laterale au pondere mai mare; centrul nu domină comparația, deoarece acolo apar frecvent persoanele.
- Primul nivel formează grupuri largi de încăperi.
- Al doilea nivel caută decoruri mai similare în interiorul fiecărei încăperi.
- O trecere de consolidare unește grupuri ale căror centroizi sunt încă suficient de apropiați.
- Indicii fotografiilor rămân raportați la lista inițială de fișiere.

## Integrare în aplicație
Această arhivă include atât modulul algoritmic, cât și sursele interfeței Qt actualizate. Arborele din aplicație afișează acum structura **Încăpere → Decor → Fotografii**, previzualizarea funcționează la selectarea unei încăperi, a unui decor sau a unei fotografii, iar exportul creează directoare imbricate `Încăpere/Decor`.

Acțiunile de mutare și unire existente operează momentan la nivel de încăpere. Unirea păstrează decorurile ca subgrupuri. În `CMakeLists.txt` nu este necesară o bibliotecă nouă; versiunea proiectului este 0.6.0.

API:

```cpp
QVector<RoomCluster> BackgroundGrouper::groupHierarchical(
    const QStringList &files,
    double decorThreshold,
    QStringList *warnings,
    const std::function<void(int)> &progress);
```

`RoomCluster::name` este numele încăperii. Fiecare `RoomCluster::decors` conține `DecorCluster`, cu `name` și `photoIndices`.

## Limitări cunoscute
- Este o versiune experimentală bazată pe descriptor vizual clasic, nu pe un model neuronal DINOv2/CLIP.
- Nu face încă segmentare semantică a persoanelor și nu poate garanta separarea perfectă a subiectului de fundal.
- Pragul pentru încăpere este derivat automat din pragul decorului (`max(0.060, decorThreshold * 2.15)`) și trebuie calibrat pe seturi reale.
- Ordinea fotografiilor poate influența încă gruparea inițială; consolidarea globală reduce, dar nu elimină acest efect.
- `QImageReader` nu decodează implicit toate fișierele Sony ARW. Pentru ARW este necesară integrarea LibRaw.
- Interfața afișează acum ierarhia, dar redenumirea manuală și mutarea fotografiilor individuale între decoruri nu sunt încă implementate.

## Testare
Codul sursă a fost actualizat pentru API-ul `groupHierarchical`, dar nu a putut fi compilat aici deoarece mediul nu are Qt 6/MSVC instalat. Nu este validat numeric pe toate fișierele Sony ARW. Testează întâi pe copii ale fotografiilor și verifică manual grupurile înainte de export.
