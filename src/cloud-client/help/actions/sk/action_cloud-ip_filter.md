# Filter IP adries

Zobraziť a zmeniť filter IP adries Cloudu v aktívnej relácii, ktorý rozhoduje, z ktorých IP adries sa môžu klienti pripojiť.

*Biela listina* obsahuje adresy, ktoré sú vždy povolené, a *čierna listina* adresy, ktoré sú vždy zablokované. O každej inej adrese rozhoduje *režim*:

- *Povoliť všetky adresy okrem adries z čiernej listiny* prepustí každú adresu, ktorá nie je na čiernej listine
- *Povoliť iba adresy z bielej listiny* prepustí iba adresy z bielej listiny

Na každý riadok sa zapíše jedna položka, buď jedna adresa (`192.168.1.10`, `2001:db8::1`), alebo podsieť v zápise CIDR (`10.0.0.0/8`, `fd00::/8`). Neplatná položka sa zobrazí pod listinami a pravidlá nie je možné použiť, kým sa neopraví.

Zmeny sa v Cloude prejavia po stlačení *Použiť*, a to naraz pre všetky jeho porty. *Obnoviť* načíta pravidlá z Cloudu znova a zahodí zmeny, ktoré neboli použité.

Pravidlá je možné meniť až po ich načítaní z Cloudu. Predvolene ich môže zobraziť a meniť iba používateľ root.

Cloud odmietne pravidlá, ktoré by zablokovali adresu, z ktorej sa pripája tento klient, a uvedie dôvod. Ostatní klienti chránení nie sú: v režime *Povoliť iba adresy z bielej listiny* sa odmietne každá adresa, ktorá nie je na bielej listine, vrátane `cloud-tool` a skriptov spustených na serveri Cloudu, ak nie je na bielej listine `127.0.0.1` alebo `::1`. Pravidlá nie je možné použiť s týmto režimom a prázdnou bielou listinou, ktorá by zablokovala všetkých klientov.
