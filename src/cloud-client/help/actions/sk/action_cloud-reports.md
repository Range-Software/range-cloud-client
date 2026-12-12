# Hlásenia

Zobraziť zoznam hlásení uložených v Cloude aktívnej relácie, zobraziť ich obsah, stiahnuť ich do súborov a odstrániť ich.

Zoznam je možné obmedziť prvým dňom (*Od*) a posledným dňom (*Do*), kedy Cloud hlásenie prijal, *typom* hlásenia, *užívateľom*, ktorý ho odoslal, a najväčším počtom hlásení (*Limit*). Zmenený filter sa použije po stlačení *Obnoviť*. Ak filtru zodpovedá viac hlásení, ako povoľuje limit, je to uvedené pod zoznamom.

*Typ* hovorí, odkiaľ hlásenie pochádza:

- *Hlásenie užívateľa* odoslal užívateľ, napríklad pomocou **Odoslať hlásenie**
- *Hlásenie o páde* pochádza z aplikácie, ktorá sa neočakávane ukončila
- *Hlásenie o používaní* odoslala aplikácia automaticky
- *Neznámy* sa zobrazí pri hláseniach, ktoré svoj typ neuvádzajú, napríklad zo starších aplikácií

Typ uvádza odosielateľ a Cloud ho neoveruje.

Stĺpec *Komentár* obsahuje iba začiatok komentára. *Zobraziť* alebo dvojité kliknutie na hlásenie zobrazí celé hlásenie aj s komentárom.

*Stiahnuť* uloží vybrané hlásenia ako textové súbory. Jedno hlásenie sa uloží do zvoleného súboru. Viac hlásení sa uloží do priečinka, každé do súboru pomenovaného podľa času prijatia a ID hlásenia, pričom súbor s rovnakým názvom sa prepíše.

*Odstrániť* po potvrdení odstráni vybrané hlásenia z Cloudu. Odstránené hlásenia nie je možné obnoviť, preto si ich najprv stiahnite, ak ich ešte môžete potrebovať.

Prístup k hláseniam určujú prístupové práva akcií `list-reports`, `report-download` a `report-remove` v Cloude.
