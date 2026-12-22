# Ildri – vurdering av VRoid Studio og Unreal Engine 5.9

**Kontrollert 22. desember 2026.** Ja, VRM4U har en egen 5.9-pakke. I [utgivelsen v1.2026.12.11](https://github.com/ruyo/VRM4U/releases/tag/v1.2026.12.11) står `VRM4U_5_9_20261211.zip` blant filene. Filnavnet kan også kontrolleres i [GitHubs utgivelsesdata](https://api.github.com/repos/ruyo/VRM4U/releases/tags/v1.2026.12.11). [Prosjektoversikten](https://github.com/ruyo/VRM4U) oppgir fortsatt 5.8 som høyeste versjon. Utgivelsen dokumenterer at en 5.9-pakke finnes. Oppstart, import og pakket Windows-spill er ikke verifisert her.

Dette er en teknisk vurdering for [#6](https://github.com/matfelhau/Alpha/issues/6). [SPILLDESIGN.md](../../SPILLDESIGN.md) fastsetter stil og plattform. Valg av modellverktøy og importtillegg er fortsatt åpent. Det er ikke installert noe eller lagt til modellfiler i denne oppgaven.

## Anbefalt beslutning

Prøv først en avgrenset import i en separat 5.9-kopi dersom Mathias velger denne veien. Bruk nøyaktig samme motorutgave som spillet. Dokumenter versjon, innstillinger og avhengigheter. Fortsett med VRM4U bare hvis modellen, materialene og animasjonene fungerer i en pakket Windows-versjon uten lokale kildefiler. Avklar om spillet faktisk trenger tillegget ved kjøring ved å kontrollere referansene til genererte ressurser og teste en ren pakking.

Hvis tillegget ikke kan lastes, gir feil i pakking eller binder spillet til uønskede kjøretidsmoduler, behold 5.9 og bruk [VRM Add-on for Blender](https://github.com/saturday06/VRM-Addon-for-Blender) i en separat arbeidskopi. Ta med mesh, skjelett og vekter via [Unreals FBX-import](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-skeletal-mesh-pipeline-in-unreal-engine). Kontroller skala, akser og bindepositur før animasjonene overføres. Regn med å måtte sette opp toon-materialer, gjennomsiktighet, ansiktsuttrykk og sekundærbevegelser på nytt. Behold den eksisterende reservefiguren til hele kjeden virker.

## Fra godkjent modell til spilltest

1. Behold den redigerbare VRoid-filen som kilde. [Eksporter VRM](https://vroid.pixiv.help/hc/en-us/articles/15760756822297-I-want-to-learn-more-about-the-VRM-export-feature) med riktig opphav og vilkår. Noter VRM-versjon og eksportvalg så resultatet kan gjenskapes.
2. Importer med den versjonsmatchende pakken etter [VRM4Us veiledning](https://ruyo.github.io/VRM4U/). Kontroller Skeletal Mesh, Skeleton, teksturer og materialer. Sjekk føtter mot bakken, høyde i cm og hvilken vei modellen vender fra spillkameraet.
3. Bruk [IK Rig og IK Retargeter](https://dev.epicgames.com/documentation/en-us/unreal-engine/ik-rig-animation-retargeting-in-unreal-engine) for å overføre lovlig tilgjengelige hvile-, løpe- og fallklipp. Juster referanseposen og kjedene for bekken, bein og armer. Eksporter klippene på målskjelettet. Test fotglidning ved spillerens fart og unngå dobbel forflytning når spillkoden allerede flytter figuren.
4. I [arenaforslaget #13](https://github.com/matfelhau/Alpha/pull/13) peker `FigurValg` på `Modell`, `Staa`, `Loep` og `Doed`. `UIldriFigure::BuildModel` sjekker at klippene bruker samme skjelett som modellen. Verifiser feltene mot den versjonen som faktisk er merget før tilkobling. Ikke erstatt en annen spillers valgte modell i felles konfigurasjon.
5. Angrepet i arenaen styrer kastearmen mens løpingen fortsetter. Match `Overarm`, `Underarm` og `Haand` mot faktiske beinnavn på samme side. Sjekk `FlammeOver` og hvor ildkula starter ved stillstand, vending, løp bakover og kast mens spilleren løper sidelengs. Kontroller også treffblink, død og omstart.
6. Test fra ren klone med manglende modell og fra pakket Windows-bygg med modellen. Sjekk at stier som bare står i konfigurasjon faktisk blir pakket. Sammenlign bildetid i samme horde før og etter byttet. Se etter doble konturer, feil hårsortering og materialer som mister farge i arenaens etterbehandling.

## Før kommersiell utgivelse

| Del | Hva må avklares |
| --- | --- |
| Egen modell laget i stabil VRoid Studio | [pixivs FAQ](https://vroid.pixiv.help/hc/en-us/articles/4405813333657-Can-I-use-the-models-created-with-VRoid-Studio-Stable-Ver-for-commercial-purposes) åpner i utgangspunktet for kommersiell bruk. Sjekk særvilkår for hvert element. Et verktøy som lar spillere generere eller eksportere egne modeller kan kreve separat avtale. |
| Innkjøpte klær, hår, teksturer, animasjoner og andres modeller | Bevar opphav, lisensversjon og kjøpsbevis. Kontroller kommersiell spillbruk, endringer, distribusjon og kreditering hver for seg. Rett til bruk i spillet gir ikke automatisk rett til å publisere råfiler i et åpent GitHub-repo. |
| VRM4U | [MIT-lisensen](https://github.com/ruyo/VRM4U/blob/v1.2026.12.11/LICENSE) tillater kommersiell distribusjon. Ta med opphavsrettsmerknaden og hele lisensmeldingen når programvaren eller vesentlige deler følger med. |
| Medfølgende biblioteker | [LICENSE_assimp](https://github.com/ruyo/VRM4U/blob/v1.2026.12.11/LICENSE_assimp) har egne krav. Kontroller hva den valgte pakken faktisk distribuerer. Inkluder relevante opphavsrettstekster, vilkår og ansvarsfraskrivelser i dokumentasjonen som følger Windows-bygget. |

Før utgivelse bør den som pakker spillet kontrollere lisensene mot de eksakte filene i leveransen og legge ved en samlet oversikt over tredjepartsrettigheter. Ved uklare rettigheter må ressursen avklares eller erstattes.
