| Startblock der Amiga-Disketten, geschrieben für dieses Projekt.
| Das Betriebssystem lädt ihn von den ersten beiden Sektoren und ruft ihn mit
| ExecBase in a6 auf. Er meldet zurück, wo dos.library beginnt: 0 in d0 und die
| Adresse in a0. Etwas anderes als 0 in d0 heißt, dass der Start nicht geht.
	.equ	FindResident, -96
	.equ	OpenLibrary, -552
	.equ	VERSION, 20		| lib_Version in ExecBase
	.equ	RT_INIT, 22		| rt_Init in struct Resident
	.equ	EB_FLAGS, 34		| eb_Flags in struct ExpansionBase
	.equ	STILLER_START, 64	| EBF_SILENTSTART

	.text
	lea	dosname(%pc),%a1
	jsr	FindResident(%a6)
	move.l	%d0,-(%sp)

| Ab Kickstart 2.0 öffnet sich das Fenster des Starts damit erst, wenn etwas
| darin stehen soll. Die Bibliothek liegt im ROM und darf offen bleiben.
	cmp.w	#36,VERSION(%a6)
	bcs.s	melden
	lea	erweiterung(%pc),%a1
	moveq	#0,%d0
	jsr	OpenLibrary(%a6)
	tst.l	%d0
	beq.s	melden
	move.l	%d0,%a0
	or.b	#STILLER_START,EB_FLAGS(%a0)

melden:
	moveq	#1,%d0
	move.l	(%sp)+,%d1
	beq.s	ende
	move.l	%d1,%a0
	move.l	RT_INIT(%a0),%a0
	moveq	#0,%d0
ende:
	rts

erweiterung:
	.asciz	"expansion.library"
dosname:
	.asciz	"dos.library"
	.balign	4
