#X si 0
- Se va implementa jocul după regulile standard de X și O
- Componenta SERVER:
   va implementa efectiv logica de joc
   va aștepta conexiuni de la jucători ce se conectează prin componenta client
   va conecta tot câte doi jucători și va gestiona jocul
   va gestiona mai multe jocuri în paralel
   după fiecare meci va permite continuarea jocului cu un meci nou folosind aceeași
  structură de jucători
   va identifica jucătorii printr-un nume
- Componenta CLIENT:
   Va implementa componenta de interfațare cu utilizatorul
   În varianta minimală se va afișa tabla de joc în mod text
   Va aștepta asignarea unui jucător partener de către componenta server
   Nu va implementa deloc logica jocului, ci va fi doar un client de interfațare, logica
  efectivă a jocului fiind implementată doar de server