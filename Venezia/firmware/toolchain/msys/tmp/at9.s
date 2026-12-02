	.file	"at9block.c"
	.text
	.core
	.p2align 1
	.type	readScalar, @function
readScalar:
	# frame: 24   24 regs
	add	$sp, -24
	ldc	$11, $lp
	sw	$5, 12($sp)
	sw	$6, 8($sp)
	sw	$11, ($sp)
	sw	$7, 4($sp)
	lw	$7, 8($2)
	mov	$5, $2
	lbu	$2, 1($2)
	mov	$6, $1
	bsr	at9Peek
	add3	$7, $7, $0
	lb	$0, ($7)
	lw	$5, 4($5)
	add3	$4, $5, $0
	lw	$2, 4($6)
	lbu	$1, ($4)
	add3	$3, $2, $1
	lw	$11, ($sp)
	sw	$3, 4($6)
	lw	$7, 4($sp)
	lw	$6, 8($sp)
	lw	$5, 12($sp)
	add	$sp, 24
	jmp	$11
	.size	readScalar, .-readScalar
	.p2align 1
	.type	readRecord, @function
readRecord:
	# frame: 24   24 regs
	add	$sp, -24
	ldc	$11, $lp
	sw	$5, 12($sp)
	sw	$6, 8($sp)
	sw	$7, 4($sp)
	sw	$11, ($sp)
	mov	$6, $1
	mov	$5, $2
	mov	$7, $3
	bnez	$4, .L6
	lbu	$2, 1($2)
	bsr	at9Peek
.L4:
	lw	$10, 4($5)
	add3	$9, $10, $0
	lbu	$0, ($9)
	lw	$4, 8($5)
	mulr	$0, $7
	add3	$0, $0, $4
	lw	$2, 4($6)
	lb	$1, ($0)
	add3	$3, $2, $1
	lw	$11, ($sp)
	sw	$3, 4($6)
	lw	$7, 4($sp)
	lw	$6, 8($sp)
	lw	$5, 12($sp)
	add	$sp, 24
	jmp	$11
.L6:
	lbu	$2, 1($2)
	bsr	at9PeekWide
	bra	.L4
	.size	readRecord, .-readRecord
	.p2align 1
	.type	readScalarWide, @function
readScalarWide:
	# frame: 24   24 regs
	add	$sp, -24
	ldc	$11, $lp
	sw	$5, 12($sp)
	sw	$6, 8($sp)
	sw	$11, ($sp)
	sw	$7, 4($sp)
	lw	$7, 8($2)
	mov	$5, $2
	lbu	$2, 1($2)
	mov	$6, $1
	bsr	at9PeekWide
	add3	$7, $7, $0
	lb	$0, ($7)
	lw	$5, 4($5)
	add3	$4, $5, $0
	lw	$2, 4($6)
	lbu	$1, ($4)
	add3	$3, $2, $1
	lw	$11, ($sp)
	sw	$3, 4($6)
	lw	$7, 4($sp)
	lw	$6, 8($sp)
	lw	$5, 12($sp)
	add	$sp, 24
	jmp	$11
	.size	readScalarWide, .-readScalarWide
	.p2align 1
	.type	readDeltaOffset.clone.3, @function
readDeltaOffset.clone.3:
	# frame: 64   32 regs   32 locals
	add3	$sp, $sp, -64 # 0xffc0
	ldc	$11, $lp
	sw	$11, 36($sp)
	sw	$5, 52($sp)
	sw	$6, 48($sp)
	sw	$7, 44($sp)
	sw	$8, 40($sp)
	lw	$10, 16($2)
	mov	$2, 3
	sw	$3, 24($sp)
	sw	$10, ($sp)
	sw	$1, 4($sp)
	bsr	at9Read
	mov	$9, $0
	mov	$8, $0
	sll	$9, 1
	sll	$8, 5
	sub	$8, $9
	movu	$7, at9ScaleFactorOffsets
	add3	$6, $8, $7
	lw	$1, 4($sp)
	mov	$2, 5
	sw	$6, 28($sp)
	bsr	at9Read
	lw	$1, 4($sp)
	mov	$2, 2
	mov	$6, $0
	bsr	at9Read
	add3	$2, $0, 3
	lw	$1, 4($sp)
	mov	$5, $0
	bsr	at9Read
	mov	$8, $0
	add	$5, 2
	sll3	$0, $5, 2
	extb	$8
	lw	$4, 24($sp)
	sll	$5, 4
	sub	$5, $0
	sb	$8, 1048($4)
	movu	$0, at9ScaleFactorBook
	add3	$3, $5, $0
	lw	$2, ($sp)
	sw	$3, 12($sp)
	blti	$2, 2, .L16
	lw	$5, 12($sp)
	lb	$3, ($5)
	extub	$6
	mov	$2, 0
	sw	$6, 8($sp)
	sw	$3, 16($sp)
	lw	$5, 24($sp)
	lw	$7, 28($sp)
	sw	$2, 20($sp)
	mov	$6, 1
	bra	.L12
.L17:
	lb	$8, 1048($5)
.L12:
	lw	$1, 4($sp)
	lw	$2, 12($sp)
	bsr	readScalar
	add3	$12, $0, $8
	lw	$2, 16($sp)
	and	$12, $2
	sb	$12, 1049($5)
	lb	$8, 1048($5)
	lb	$10, ($7)
	lw	$9, 8($sp)
	sub	$8, $10
	add3	$1, $9, $8
	extb	$1
	mov	$4, 31
	sltu3	$0, $4, $1
	sb	$1, 1048($5)
	beqz	$0, .L11
	mov	$11, -267 # 0xfef5
	sw	$11, 20($sp)
.L11:
	add	$6, 1
	lw	$3, ($sp)
	slt3	$0, $6, $3
	add	$5, 1
	add	$7, 1
	bnez	$0, .L17
.L10:
	lw	$2, ($sp)
	lw	$11, 24($sp)
	lw	$12, 28($sp)
	lw	$10, ($sp)
	add	$2, -1
	add3	$5, $11, $2
	add3	$9, $12, $10
	lb	$4, 1048($5)
	lb	$8, -1($9)
	lw	$1, 8($sp)
	sub	$4, $8
	add3	$7, $1, $4
	extb	$7
	mov	$6, 31
	sltu3	$0, $6, $7
	sb	$7, 1048($5)
	bnez	$0, .L18
.L13:
	lw	$11, 36($sp)
	lw	$0, 20($sp)
	lw	$8, 40($sp)
	lw	$7, 44($sp)
	lw	$6, 48($sp)
	lw	$5, 52($sp)
	add3	$sp, $sp, 64
	jmp	$11
.L18:
	mov	$3, -267 # 0xfef5
	sw	$3, 20($sp)
	bra	.L13
.L16:
	extub	$6
	mov	$12, 0
	sw	$6, 8($sp)
	sw	$12, 20($sp)
	bra	.L10
	.size	readDeltaOffset.clone.3, .-readDeltaOffset.clone.3
	.p2align 1
	.type	readDistanceFromPrevious.clone.6, @function
readDistanceFromPrevious.clone.6:
	# frame: 48   32 regs   16 locals
	add3	$sp, $sp, -48 # 0xffd0
	ldc	$11, $lp
	sw	$5, 36($sp)
	sw	$6, 32($sp)
	sw	$7, 28($sp)
	sw	$8, 24($sp)
	sw	$11, 20($sp)
	lw	$0, 16($2)
	sw	$0, 8($sp)
	sw	$1, 4($sp)
	mov	$0, -270 # 0xfef2
	bnez	$3, .L28
	lw	$11, 20($sp)
	lw	$8, 24($sp)
	lw	$7, 28($sp)
	lw	$6, 32($sp)
	lw	$5, 36($sp)
	add3	$sp, $sp, 48
	jmp	$11
.L28:
	lw	$6, 4($2)
	mov	$2, 2
	lw	$5, 8($sp)
	sw	$4, ($sp)
	bsr	at9Read
	mov	$4, $0
	mov	$3, $0
	sll	$4, 2
	sll	$3, 4
	sub	$3, $4
	movu	$1, at9ScaleFactorSignedBook
	add3	$2, $3, $1
	min	$5, $6
	sw	$2, 12($sp)
	lw	$4, ($sp)
	blti	$5, 1, .L21
	mov	$7, $4
	lw	$6, 48($sp)
	mov	$8, 0
.L22:
	lbu	$11, 512($7)
	lw	$1, 4($sp)
	lw	$2, 12($sp)
	sw	$11, ($sp)
	bsr	readScalar
	lw	$12, ($sp)
	add3	$10, $12, $0
	add	$8, 1
	and3	$9, $10, 0x1f
	slt3	$0, $8, $5
	sb	$9, 1048($6)
	add	$7, 1
	add	$6, 1
	bnez	$0, .L22
.L21:
	lw	$7, 8($sp)
	slt3	$0, $5, $7
	beqz	$0, .L25
	add3	$8, $5, 1048 # 0x418
	lw	$2, 48($sp)
	add3	$6, $2, $8
.L23:
	lw	$1, 4($sp)
	mov	$2, 5
	bsr	at9Read
	sb	$0, ($6)
	add	$5, 1
	lw	$1, 8($sp)
	slt3	$0, $5, $1
	add	$6, 1
	bnez	$0, .L23
.L25:
	lw	$11, 20($sp)
	mov	$0, 0
	lw	$8, 24($sp)
	lw	$7, 28($sp)
	lw	$6, 32($sp)
	lw	$5, 36($sp)
	add3	$sp, $sp, 48
	jmp	$11
	.size	readDistanceFromPrevious.clone.6, .-readDistanceFromPrevious.clone.6
	.p2align 1
	.globl at9ChannelsOfBlock
	.type	at9ChannelsOfBlock, @function
at9ChannelsOfBlock:
	beqz	$1, .L31
	beqi	$1, 1, .L33
	mov	$0, -1 # 0xffff
	ret
.L31:
	mov	$0, 1
	ret
.L33:
	mov	$0, 2
	ret
	.size	at9ChannelsOfBlock, .-at9ChannelsOfBlock
	.p2align 1
	.globl at9DecodeBlock
	.type	at9DecodeBlock, @function
at9DecodeBlock:
	# frame: 592   32 regs   552 locals   4 args
	add	$sp, -32
	ldc	$11, $lp
	sw	$5, 20($sp)
	sw	$6, 16($sp)
	sw	$7, 12($sp)
	sw	$8, 8($sp)
	sw	$11, 4($sp)
	add3	$sp, $sp, -560 # 0xfdd0
	sw	$1, 72($sp)
	sw	$2, 328($sp)
	sw	$3, 348($sp)
	sw	$4, 332($sp)
	beqz	$4, .L172
	beqi	$4, 1, .L253
	mov	$2, -1 # 0xffff
	sw	$2, 336($sp)
	bra	.L35
.L172:
	mov	$1, 1
	sw	$1, 336($sp)
.L35:
	add3	$3, $sp, 412 # 0x19c
	mov	$1, $3
	sw	$3, 12($sp)
	mov	$2, 0
	mov	$3, 132
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	memset
	lw	$1, 72($sp)
	bsr	at9ReadBit
	lw	$12, 72($sp)
	lw	$3, 28($12)
	mov	$5, $0
	sw	$0, 480($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	beqz	$3, .L254
	bgei	$3, 1, .L255
.L38:
	lw	$1, 72($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	at9ReadBit
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	bnez	$0, .L39
	lw	$1, 72($sp)
	mov	$2, 4
	bsr	at9Read
	lw	$2, 72($sp)
	lw	$10, 8($2)
	movu	$1, at9MaxBand
	add3	$9, $1, $10
	lbu	$6, ($9)
	mov	$5, $0
	slt3	$0, $6, $0
	lw	$9, 20($sp)
	mov	$6, -281 # 0xfee7
	lw	$10, 24($sp)
	bnez	$0, .L37
	movu	$4, at9BandToQuantUnits
	add3	$3, $4, $5
	lbu	$3, ($3)
	lw	$12, 328($sp)
	lw	$11, 332($sp)
	sw	$3, ($12)
	beqi	$11, 1, .L256
	lw	$11, 328($sp)
	sw	$3, 8($11)
.L42:
	lw	$1, 72($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	at9ReadBit
	lw	$9, 328($sp)
	sw	$0, 12($9)
	lw	$10, 24($sp)
	lw	$9, 20($sp)
	bnez	$0, .L257
	lw	$3, 328($sp)
	lw	$2, ($3)
	sw	$2, 16($3)
.L168:
	lw	$11, 328($sp)
	lw	$1, 72($sp)
	mov	$2, 2
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	sw	$11, 476($sp)
	bsr	at9Read
	sw	$0, 484($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	bnez	$0, .L45
	lw	$1, 72($sp)
	mov	$2, 6
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, 6
	sw	$0, 520($sp)
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, 5
	sw	$0, 524($sp)
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, 5
	sw	$0, 528($sp)
	bsr	at9Read
	lw	$10, 524($sp)
	add	$10, 1
	sw	$10, 524($sp)
	sw	$0, 532($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
.L46:
	lw	$1, 72($sp)
	mov	$2, 4
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	at9Read
	lw	$5, 476($sp)
	lw	$9, ($5)
	sw	$0, 536($sp)
	slt3	$0, $9, $0
	mov	$6, -261 # 0xfefb
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	beqz	$0, .L258
.L37:
	add3	$sp, $sp, 560 # 0x230
	lw	$11, 4($sp)
	mov	$0, $6
	lw	$8, 8($sp)
	lw	$7, 12($sp)
	lw	$6, 16($sp)
	lw	$5, 20($sp)
	add3	$sp, $sp, 32
	jmp	$11
.L253:
	mov	$0, 2
	sw	$0, 336($sp)
	bra	.L35
.L255:
	mov	$6, -571 # 0xfdc5
	bnez	$0, .L38
	bra	.L37
.L45:
	mov	$5, 31
	lw	$1, 72($sp)
	mov	$2, 5
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	sw	$5, 524($sp)
	sw	$5, 532($sp)
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, 5
	sw	$0, 520($sp)
	bsr	at9Read
	sw	$0, 528($sp)
	lw	$10, 24($sp)
	lw	$9, 20($sp)
	bra	.L46
.L257:
	lw	$1, 72($sp)
	mov	$2, 4
	bsr	at9Read
	mov	$3, $0
	slt3	$0, $0, $5
	mov	$6, -283 # 0xfee5
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	bnez	$0, .L37
	movu	$1, at9BandToQuantUnits
	add3	$6, $1, $3
	lbu	$4, ($6)
	lw	$12, 328($sp)
	sw	$4, 16($12)
	bra	.L168
.L39:
	mov	$6, -280 # 0xfee8
	bnez	$5, .L168
	bra	.L37
.L256:
	lw	$1, 72($sp)
	mov	$2, 4
	bsr	at9Read
	mov	$1, $0
	slt3	$0, $5, $0
	add	$6, -1
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	bnez	$0, .L37
	movu	$3, at9BandToQuantUnits
	add3	$2, $3, $1
	lbu	$6, ($2)
	lw	$1, 328($sp)
	sw	$6, 8($1)
	bra	.L42
.L254:
	mov	$6, -571 # 0xfdc5
	bnei	$0, 1, .L38
	bra	.L37
.L258:
	lw	$3, 520($sp)
	slt3	$12, $3, 48
	add	$6, -1
	beqz	$12, .L37
	lw	$0, 524($sp)
	slt3	$4, $0, 49
	add	$6, -1
	beqz	$4, .L37
	slt3	$0, $0, $3
	beqz	$0, .L48
	add	$6, -1
	bra	.L37
.L48:
	lw	$12, 332($sp)
	bnez	$12, .L169
	sw	$12, 540($sp)
	mov	$6, 1
.L50:
	lw	$5, 12($5)
	beqz	$5, .L53
	mov	$5, 0
	bra	.L54
.L55:
	lw	$1, 72($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	add	$5, 1
	bsr	at9ReadBit
	lw	$10, 24($sp)
	lw	$9, 20($sp)
.L54:
	slt3	$0, $5, $6
	bnez	$0, .L55
.L53:
	lw	$1, 72($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	at9ReadBit
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	beqz	$0, .L56
	lw	$1, 72($sp)
	mov	$2, 2
	bsr	at9Read
	lw	$12, 72($sp)
	mov	$1, $12
	mov	$2, 5
	lw	$6, 4($12)
	bsr	at9Read
	add3	$10, $0, $6
	lw	$9, 72($sp)
	sw	$10, 4($9)
	lw	$10, 24($sp)
	lw	$9, 20($sp)
.L56:
	lw	$4, 476($sp)
	lw	$5, 520($sp)
	lw	$4, ($4)
	mov	$2, $5
	min	$2, $4
	blti	$2, 1, .L183
	add3	$3, $sp, 412 # 0x19c
	lw	$1, 12($sp)
	nor	$1, $1
	add3	$11, $3, $2
	add3	$3, $1, $11
	add3	$1, $sp, 412 # 0x19c
	lb	$0, 528($sp)
	add	$1, 1
	and3	$12, $3, 0x1
	sb	$0, 412($sp)
	beq	$1, $11, .L57
	beqz	$12, .L239
	sb	$0, ($1)
	add3	$1, $sp, 412 # 0x19c
	add	$1, 2
	beq	$1, $11, .L57
.L239:
	srl	$3, 1
	add	$3, -1
	repeat	$3,.L291
.L58:
	sb	$0, ($1)
.L291:
	sb	$0, 1($1)
	add	$1, 2
	# repeat end
.L57:
	lw	$12, 524($sp)
	mov	$3, $12
	sub	$3, $5
	blti	$3, 1, .L59
	add	$3, -1
	mov	$11, $3
	sll3	$0, $3, 2
	sll	$11, 6
	lw	$1, 528($sp)
	lw	$3, 532($sp)
	sub	$11, $0
	movu	$5, at9GradientCurves
	sub	$3, $1
	min	$12, $4
	add3	$11, $11, $5
	blti	$3, 1, .L60
	slt3	$0, $2, $12
	beqz	$0, .L59
	add3	$5, $sp, 412 # 0x19c
	add3	$0, $5, $2
	add	$3, -1
	add3	$6, $1, 1
	mov	$1, $0
	sw	$3, 76($sp)
	nor	$1, $1
	add3	$3, $5, $12
	add3	$1, $1, $3
	add	$1, 1
	lw	$5, 76($sp)
	erepeat	.L292
	lh	$3, ($11)
	mulr	$3, $5
	sra	$3, 10
	add3	$3, $6, $3
	sb	$3, ($0)
	add	$11, 2
	add	$0, 1
.L292:
	add	$1, -1
	beqz	$1, .L293
	# erepeat end
.L293:
	mov	$0, $2
	nor	$0, $0
	add3	$11, $2, 1
	add3	$2, $0, $12
	add3	$2, $11, $2
.L59:
	slt3	$0, $2, $4
	beqz	$0, .L63
	add3	$5, $sp, 412 # 0x19c
	add3	$0, $5, $2
	mov	$6, $0
	add3	$4, $5, $4
	nor	$6, $6
	lb	$1, 532($sp)
	add3	$3, $6, $4
	add3	$2, $0, 1
	and3	$11, $3, 0x1
	sb	$1, ($0)
	beq	$2, $4, .L63
	beqz	$11, .L235
	sb	$1, ($2)
	add3	$2, $0, 2
	beq	$2, $4, .L63
.L235:
	srl	$3, 1
	add	$3, -1
	repeat	$3,.L290
.L66:
	sb	$1, ($2)
.L290:
	sb	$1, 1($2)
	add	$2, 2
	# repeat end
.L63:
	lw	$4, 336($sp)
	blti	$4, 1, .L67
	lw	$12, 348($sp)
	lw	$3, 328($sp)
	add3	$2, $12, -1144 # 0xfb88
	mov	$11, 0
	add3	$1, $sp, 444 # 0x1bc
	sw	$3, 364($sp)
	sw	$12, 292($sp)
	sw	$2, 344($sp)
	sw	$11, 340($sp)
	sw	$1, 8($sp)
	sw	$10, 372($sp)
	sw	$9, 368($sp)
.L149:
	lw	$0, 364($sp)
	lw	$9, 20($0)
	lw	$1, 72($sp)
	mov	$2, 2
	sw	$9, 156($sp)
	bsr	at9Read
	lw	$10, 340($sp)
	bnez	$10, .L68
	beqz	$0, .L251
	beqi	$0, 1, .L259
	beqi	$0, 2, .L260
	lw	$2, 476($sp)
	lw	$12, 16($2)
	mov	$4, -270 # 0xfef2
	lw	$5, 480($sp)
	sw	$12, 76($sp)
	sw	$4, 80($sp)
	bnez	$5, .L261
.L70:
	lw	$5, 72($sp)
	lw	$2, 20($5)
	beqi	$2, 1, .L92
	lw	$12, 28($5)
	add	$12, 1
	beq	$2, $12, .L92
	lw	$3, 292($sp)
	lw	$1, 156($sp)
	add3	$2, $3, 1048 # 0x418
	add3	$1, $1, 512 # 0x200
	mov	$3, 32
	bsr	memcpy
.L92:
	lw	$11, 80($sp)
	bnez	$11, .L249
	lw	$6, 536($sp)
	sll	$6, 5
	movu	$2, at9GradientCurveBoundary
	lw	$5, 484($sp)
	add3	$4, $6, $2
	bnez	$5, .L262
.L93:
	lw	$12, 12($sp)
	lw	$1, 8($sp)
	sub	$12, $1
	add3	$11, $sp, 412 # 0x19c
	lw	$3, 292($sp)
	nor	$12, $12
	repeat	$12,.L288
.L104:
	lb	$0, ($11)
	lb	$2, 1048($3)
	sub	$2, $0
	extub	$2
	mov	$0, $2
	extb	$0
	lb	$1, 32($11)
	beqi	$5, 1, .L263
	add3	$2, $2, $1
	extub	$2
	beqi	$5, 2, .L264
	beqi	$5, 3, .L265
.L100:
	mov	$9, 1
	lb	$2, ($4)
	max	$0, $9
	add3	$2, $0, $2
	extb	$2
	mov	$6, $2
	mov	$1, 15
	min	$6, $1
	slt3	$10, $2, 30
	sb	$6, 1080($3)
	beqz	$10, .L196
	slt3	$0, $2, 16
	bnez	$0, .L197
	add	$2, -15
	extb	$2
.L103:
	sb	$2, 1112($3)
	add	$11, 1
.L288:
	add	$3, 1
	add	$4, 1
	# repeat end
	lw	$4, 540($sp)
	lw	$5, 340($sp)
	beq	$4, $5, .L266
	lw	$10, 328($sp)
	lw	$3, 8($10)
	sw	$3, 216($sp)
.L106:
	lw	$2, 292($sp)
	lw	$0, 292($sp)
	add3	$1, $2, 1024 # 0x400
	add3	$9, $0, 1016 # 0x3f8
	mov	$2, 0
	mov	$3, 24
	sw	$9, 80($sp)
	sw	$1, 352($sp)
	bsr	memset
	lw	$6, 216($sp)
	bgei	$6, 13, .L267
	lw	$11, 216($sp)
	bgei	$11, 10, .L268
	lw	$6, 216($sp)
	mov	$5, 0
	add	$6, -1
.L110:
	lw	$2, 216($sp)
	lw	$1, 292($sp)
	add	$2, -2
	add3	$12, $1, $6
	add3	$9, $1, $2
	lb	$10, 1048($12)
	lb	$3, 1048($9)
	sub	$10, $3
	blti	$10, 3, .L114
	lw	$11, 80($sp)
	add3	$0, $11, $6
	mov	$4, 1
	sb	$4, ($0)
.L114:
	lw	$10, 216($sp)
	bgei	$10, 14, .L269
	lw	$2, 216($sp)
	beqi	$2, 13, .L118
.L119:
	lw	$12, 292($sp)
	mov	$9, 0
	sw	$8, 84($sp)
	sw	$12, 396($sp)
	sw	$9, 196($sp)
	sw	$7, 80($sp)
	mov	$8, $12
	bra	.L125
.L272:
	sll3	$0, $7, 2
	sll	$7, 4
	sub	$7, $0
	add3	$11, $7, -60 # 0xffc4
	movu	$2, at9SpectrumLowBook
	add3	$7, $11, $2
	lw	$1, 72($sp)
	mov	$2, $7
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	sw	$12, 28($sp)
	bsr	readScalar
	lw	$1, 72($sp)
	mov	$2, $7
	sw	$0, 32($sp)
	bsr	readScalar
	lw	$3, 32($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	lw	$12, 28($sp)
.L123:
	sll	$3, $10
	mov	$6, $9
	mov	$4, $3
	sw	$3, 224($sp)
	sra	$6, 31
	sra	$3, 31
	mul	$4, $6
	mov	$2, $3
	maddr	$2, $9
	mulu	$4, $9
	ldc	$11, $hi
	sw	$3, 228($sp)
	add3	$3, $2, $11
	mov	$4, $3
	sll	$0, $10
	mov	$5, $9
	sra	$4, 31
	ldc	$9, $lo
	sw	$9, 240($sp)
	sw	$3, 244($sp)
	mov	$9, $0
	sw	$3, 256($sp)
	sw	$4, 260($sp)
	sw	$3, ($8)
	sw	$0, 232($sp)
	sra	$0, 31
	mul	$9, $6
	mov	$7, $0
	maddr	$7, $5
	mulu	$9, $5
	ldc	$4, $hi
	add3	$3, $7, $4
	lw	$9, 196($sp)
	mov	$10, $3
	sw	$3, 252($sp)
	sw	$3, 264($sp)
	ldc	$11, $lo
	sra	$3, 31
	add	$9, 1
	sw	$0, 236($sp)
	sw	$11, 248($sp)
	sw	$3, 268($sp)
	add	$12, 1
	sw	$10, 4($8)
	add	$8, 8
	sw	$9, 196($sp)
	beqi	$9, 8, .L270
.L125:
	lb	$5, 1080($12)
	add3	$7, $5, 1
	movu	$3, at9SpectrumScale
	sll	$5, 2
	add3	$1, $3, $5
	mov	$10, 32
	lw	$9, ($1)
	sub	$10, $7
	bgei	$7, 8, .L271
	bgei	$7, 5, .L272
	mov	$6, $7
	sll3	$0, $7, 2
	sll	$6, 4
	sub	$6, $0
	add	$6, -24
	movu	$5, at9PairBook
	mov	$3, 3
	lw	$1, 72($sp)
	add3	$2, $5, $6
	mov	$4, 0
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	sw	$12, 28($sp)
	bsr	readRecord
	lb	$3, 1($0)
	lw	$12, 28($sp)
	lb	$0, 2($0)
	lw	$10, 24($sp)
	lw	$9, 20($sp)
	bra	.L123
.L196:
	mov	$2, 15
	bra	.L103
.L263:
	add3	$0, $0, $1
	sra	$0, 1
	bra	.L100
.L197:
	mov	$2, 0
	bra	.L103
.L264:
	sll3	$0, $2, 1
	add3	$9, $0, $2
	mov	$0, $9
	extb	$0
	sra	$0, 3
	bra	.L100
.L265:
	mov	$0, $2
	extb	$0
	sra	$0, 2
	bra	.L100
.L271:
	blti	$7, 10, .L273
	lw	$1, 72($sp)
	mov	$2, $7
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	sw	$12, 28($sp)
	bsr	at9ReadWide
	lw	$1, 72($sp)
	mov	$2, $7
	sw	$0, 32($sp)
	bsr	at9ReadWide
	lw	$3, 32($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	lw	$12, 28($sp)
	bra	.L123
.L270:
	lw	$12, 292($sp)
	sw	$6, 380($sp)
	add3	$12, $12, 64
	lw	$6, 216($sp)
	sw	$5, 376($sp)
	lw	$8, 84($sp)
	lw	$7, 80($sp)
	sw	$12, 168($sp)
	blti	$6, 9, .L199
	lw	$5, 292($sp)
	sw	$5, 160($sp)
	mov	$5, $12
.L137:
	movu	$1, at9UnitCoefficientCounts
	lw	$4, 196($sp)
	add3	$9, $1, $4
	lbu	$11, ($9)
	sw	$11, 156($sp)
	lw	$10, 160($sp)
	lb	$6, 1088($10)
	movu	$2, at9SpectrumScale
	sll3	$0, $6, 2
	add3	$0, $2, $0
	lw	$3, 156($sp)
	lw	$2, ($0)
	beqi	$3, 4, .L200
	beqi	$3, 8, .L201
	beqz	$3, .L129
	mov	$3, 2
.L128:
	sll3	$0, $3, 1
	mov	$11, $3
	sw	$0, 200($sp)
	sll	$11, 2
	sll3	$0, $3, 4
	add	$6, 1
	mov	$9, 32
	mov	$8, $2
	sub	$0, $11
	sub	$9, $6
	mov	$7, $2
	sra	$8, 31
	sw	$0, 180($sp)
	mov	$10, 0
.L136:
	bgei	$6, 8, .L274
	beqi	$6, 2, .L275
	bgei	$6, 5, .L135
	lw	$11, 160($sp)
	lb	$2, 1024($11)
	lw	$12, 200($sp)
	add3	$3, $12, $2
	sll	$3, 1
	add3	$1, $3, $6
	sll3	$0, $1, 2
	sll	$1, 4
	sub	$1, $0
	add3	$11, $1, -36 # 0xffdc
	movu	$4, at9PairHighBook
	add3	$2, $11, $4
	lw	$1, 72($sp)
	mov	$3, 3
	mov	$4, 1
	sw	$2, 76($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	readRecord
	lb	$9, 1($0)
	lb	$10, 2($0)
	mov	$4, 1
	lw	$1, 72($sp)
	lw	$2, 76($sp)
	mov	$3, 3
	sw	$10, 80($sp)
	sw	$9, 28($sp)
	bsr	readRecord
	lb	$4, 1($0)
	lw	$9, 20($sp)
	lb	$0, 2($0)
	lw	$10, 24($sp)
	lw	$12, 28($sp)
.L133:
	sll	$12, $9
	sw	$12, 40($sp)
	mov	$2, $12
	sra	$12, 31
	sw	$12, 44($sp)
	mul	$2, $8
	mov	$2, $12
	lw	$12, 40($sp)
	maddr	$2, $7
	mulu	$12, $7
	ldc	$3, $hi
	ldc	$11, $lo
	sw	$11, 88($sp)
	add3	$11, $2, $3
	mov	$12, $11
	lw	$3, 80($sp)
	sll	$3, $9
	sra	$12, 31
	sw	$11, 92($sp)
	sw	$11, 120($sp)
	sw	$12, 124($sp)
	sw	$11, ($5)
	mov	$12, $3
	sw	$3, 48($sp)
	sra	$3, 31
	mul	$12, $8
	mov	$2, $3
	maddr	$2, $7
	mulu	$12, $7
	ldc	$1, $hi
	sw	$3, 52($sp)
	ldc	$3, $lo
	sw	$3, 96($sp)
	add3	$3, $2, $1
	mov	$11, $3
	sll	$4, $9
	sra	$11, 31
	sw	$3, 100($sp)
	sw	$3, 128($sp)
	sw	$11, 132($sp)
	mov	$12, $4
	sw	$3, 4($5)
	sw	$4, 56($sp)
	sra	$4, 31
	mul	$12, $8
	mov	$3, $4
	maddr	$3, $7
	mulu	$12, $7
	ldc	$1, $hi
	add3	$11, $3, $1
	mov	$2, $11
	ldc	$12, $lo
	sll	$0, $9
	sra	$2, 31
	sw	$4, 60($sp)
	sw	$12, 104($sp)
	sw	$11, 108($sp)
	mov	$12, $0
	sw	$11, 136($sp)
	sw	$2, 140($sp)
	sw	$11, 8($5)
	sw	$0, 64($sp)
	sra	$0, 31
	mul	$12, $8
	mov	$11, $0
	maddr	$11, $7
	mulu	$12, $7
	ldc	$4, $hi
	add3	$2, $11, $4
	sw	$0, 68($sp)
	add	$10, 4
	ldc	$0, $lo
	lw	$1, 156($sp)
	sw	$0, 112($sp)
	mov	$12, $2
	sw	$2, 116($sp)
	sw	$2, 144($sp)
	slt3	$0, $10, $1
	sra	$2, 31
	sw	$2, 148($sp)
	sw	$12, 12($5)
	add	$5, 16
	bnez	$0, .L136
.L129:
	lw	$9, 160($sp)
	lw	$6, 196($sp)
	add	$9, 1
	add	$6, 1
	sw	$9, 160($sp)
	lw	$9, 216($sp)
	slt3	$0, $6, $9
	sw	$6, 196($sp)
	bnez	$0, .L137
	slt3	$10, $9, 30
	beqz	$10, .L138
.L139:
	mov	$3, 0
	lw	$2, 352($sp)
	erepeat	.L294
	sw	$3, ($5)
	sw	$3, 4($5)
	sw	$3, 8($5)
	sw	$3, 12($5)
	sw	$3, 16($5)
	sw	$3, 20($5)
	sw	$3, 24($5)
	sw	$3, 28($5)
	add3	$5, $5, 32
.L294:
	sltu3	$0, $5, $2
	beqz	$0, .L295
	# erepeat end
.L295:
.L138:
	mov	$4, 0
	sw	$4, 196($sp)
	sw	$7, 80($sp)
	lw	$5, 292($sp)
	lw	$4, 388($sp)
	lw	$3, 384($sp)
	lw	$6, 396($sp)
	sw	$8, 84($sp)
	mov	$7, 0
.L141:
	lb	$2, 1112($5)
	blti	$2, 1, .L140
	add3	$8, $2, 1
	movu	$1, at9SpectrumScaleFine
	sll	$2, 2
	add3	$0, $1, $2
	lw	$11, ($0)
	mov	$2, $8
	lw	$1, 72($sp)
	sw	$11, 20($sp)
	bsr	at9ReadWide
	mov	$2, $8
	lw	$1, 72($sp)
	sw	$0, 544($sp)
	sw	$0, 24($sp)
	bsr	at9ReadWide
	mov	$2, 32
	sub	$2, $8
	lw	$8, 24($sp)
	lw	$4, 20($sp)
	sll	$8, $2
	mov	$3, $4
	sw	$8, 272($sp)
	mov	$1, $8
	sra	$4, 31
	sra	$8, 31
	lw	$9, 272($sp)
	mul	$1, $4
	mov	$12, $8
	maddr	$12, $3
	mulu	$9, $3
	sw	$8, 276($sp)
	ldc	$8, $hi
	add3	$12, $12, $8
	mov	$9, $12
	sw	$0, 548($sp)
	ldc	$1, $lo
	sll	$0, $2
	sra	$9, 31
	sw	$1, 296($sp)
	sw	$9, 316($sp)
	lw	$1, ($6)
	mov	$9, $0
	add3	$8, $1, $12
	sra	$9, 31
	sw	$12, 300($sp)
	sw	$12, 312($sp)
	mul	$0, $4
	sw	$8, ($6)
	mov	$8, $9
	maddr	$8, $3
	mulu	$0, $3
	ldc	$10, $hi
	add3	$2, $8, $10
	lw	$12, 4($6)
	mov	$1, $2
	sw	$0, 280($sp)
	sra	$1, 31
	ldc	$0, $lo
	add3	$8, $12, $2
	sw	$9, 284($sp)
	sw	$0, 304($sp)
	sw	$2, 308($sp)
	sw	$2, 320($sp)
	sw	$1, 324($sp)
	sw	$8, 4($6)
.L140:
	add	$7, 1
	add	$6, 8
	add	$5, 1
	bnei	$7, 8, .L141
	lw	$5, 216($sp)
	sw	$7, 196($sp)
	sw	$4, 388($sp)
	sw	$3, 384($sp)
	lw	$8, 84($sp)
	lw	$7, 80($sp)
	blti	$5, 9, .L142
	lw	$6, 292($sp)
	sw	$8, 356($sp)
	sw	$7, 352($sp)
	sw	$6, 200($sp)
	add3	$3, $sp, 560 # 0x230
	lw	$8, 372($sp)
	lw	$7, 368($sp)
	lw	$10, 404($sp)
	lw	$9, 400($sp)
.L148:
	movu	$0, at9UnitCoefficientCounts
	lw	$11, 196($sp)
	add3	$4, $0, $11
	lbu	$12, ($4)
	sw	$12, 180($sp)
	lw	$2, 200($sp)
	lb	$2, 1120($2)
	blti	$2, 1, .L143
	add3	$4, $2, 1
	movu	$6, at9SpectrumScaleFine
	sll	$2, 2
	add3	$5, $6, $2
	lw	$1, ($5)
	mov	$12, 32
	mov	$8, $1
	sub	$12, $4
	sra	$8, 31
	mov	$7, 0
	sw	$4, 80($sp)
	sw	$12, 76($sp)
	sw	$1, 208($sp)
	sw	$8, 212($sp)
	sw	$7, 156($sp)
.L146:
	add3	$5, $sp, 544 # 0x220
	mov	$6, $5
	sw	$10, 164($sp)
	sw	$9, 160($sp)
.L144:
	lw	$1, 72($sp)
	lw	$2, 80($sp)
	sw	$3, 32($sp)
	bsr	at9ReadWide
	sw	$0, ($6)
	lw	$3, 32($sp)
	add	$6, 4
	bne	$6, $3, .L144
	lw	$9, 168($sp)
	mov	$0, $9
	lw	$2, 212($sp)
	lw	$1, 208($sp)
	erepeat	.L296
	lw	$8, ($5)
	lw	$7, 76($sp)
	sll	$8, $7
	mov	$7, $8
	sra	$8, 31
	mul	$2, $7
	mov	$11, $8
	maddr	$11, $1
	mulu	$7, $1
	ldc	$10, $hi
	add3	$4, $11, $10
	lw	$6, ($0)
	mov	$12, $4
	add3	$6, $6, $4
	add	$5, 4
	sw	$6, ($0)
	ldc	$9, $lo
	mov	$10, $4
	sra	$12, 31
.L296:
	add	$0, 4
	beq	$3, $5, .L297
	# erepeat end
.L297:
	lw	$1, 156($sp)
	lw	$5, 168($sp)
	add	$1, 4
	lw	$2, 180($sp)
	add	$5, 16
	slt3	$0, $1, $2
	sw	$12, 188($sp)
	sw	$4, 184($sp)
	sw	$5, 168($sp)
	sw	$1, 156($sp)
	bnez	$0, .L146
.L147:
	lw	$12, 196($sp)
	add	$12, 1
	lw	$2, 200($sp)
	lw	$1, 216($sp)
	add	$2, 1
	slt3	$0, $12, $1
	sw	$12, 196($sp)
	sw	$2, 200($sp)
	bnez	$0, .L148
	sw	$8, 372($sp)
	sw	$7, 368($sp)
	lw	$8, 356($sp)
	lw	$7, 352($sp)
	sw	$10, 404($sp)
	sw	$9, 400($sp)
.L142:
	lw	$4, 340($sp)
	add	$4, 1
	lw	$11, 364($sp)
	lw	$6, 292($sp)
	lw	$10, 344($sp)
	lw	$3, 336($sp)
	add	$11, 4
	add3	$5, $6, 1144 # 0x478
	add3	$9, $10, 1144 # 0x478
	slt3	$0, $4, $3
	sw	$4, 340($sp)
	sw	$11, 364($sp)
	sw	$5, 292($sp)
	sw	$9, 344($sp)
	bnez	$0, .L149
.L67:
	lw	$8, 332($sp)
	beqi	$8, 1, .L150
.L160:
	lw	$7, 336($sp)
	blti	$7, 1, .L152
	lw	$8, 476($sp)
	lw	$6, 348($sp)
	mov	$7, 0
	mov	$4, 31
.L166:
	mov	$3, $6
	lw	$5, ($8)
	mov	$9, $6
	mov	$0, 7
	repeat	$0,.L283
.L161:
	lb	$10, 1048($9)
	mov	$1, $4
	sub	$1, $10
	mov	$11, $1
	mov	$2, 31
	lw	$12, ($3)
	lw	$10, 4($3)
	min	$11, $2
	sra	$12, $11
	sra	$10, $11
	sw	$12, ($3)
	sw	$10, 4($3)
.L283:
	add	$9, 1
	add	$3, 8
	# repeat end
	add3	$12, $6, 64
	blti	$5, 9, .L162
	movh	$10, %hi(at9UnitCoefficientCounts+8)
	movu	$3, at9UnitCoefficientCounts
	add3	$10, $10, %lo(at9UnitCoefficientCounts+8)
	add3	$5, $5, $3
	mov	$11, $6
.L165:
	lb	$1, 1056($11)
	mov	$0, $4
	sub	$0, $1
	mov	$2, 31
	lbu	$9, ($10)
	min	$0, $2
	beqz	$9, .L163
	mov	$3, $12
	add3	$1, $9, -1 # 0xffff
	blti	$9, 1, .L276
.L247:
	repeat	$1,.L282
.L164:
	lw	$2, ($3)
	sra	$2, $0
.L282:
	sw	$2, ($3)
	add	$3, 4
	# repeat end
.L163:
	add	$10, 1
	add	$11, 1
	beq	$10, $5, .L162
	sll	$9, 2
	add3	$12, $12, $9
	bra	.L165
.L135:
	lw	$4, 160($sp)
	lb	$11, 1024($4)
	sll3	$0, $11, 1
	sll	$11, 3
	sub	$11, $0
	add3	$12, $11, $6
	lw	$2, 180($sp)
	add3	$3, $12, $2
	sll3	$0, $3, 2
	sll	$3, 4
	sub	$3, $0
	add3	$1, $3, -60 # 0xffc4
	movu	$0, at9SpectrumBook
	add3	$4, $1, $0
	mov	$2, $4
	lw	$1, 72($sp)
	sw	$4, 76($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	readScalarWide
	lw	$1, 72($sp)
	lw	$2, 76($sp)
	sw	$0, 28($sp)
	bsr	readScalarWide
	lw	$1, 72($sp)
	lw	$2, 76($sp)
	sw	$0, 80($sp)
	bsr	readScalarWide
	lw	$1, 72($sp)
	lw	$2, 76($sp)
	sw	$0, 36($sp)
	bsr	readScalarWide
	lw	$12, 28($sp)
	lw	$10, 24($sp)
	lw	$9, 20($sp)
	lw	$4, 36($sp)
	bra	.L133
.L274:
	blti	$6, 10, .L277
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	at9ReadWide
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$0, 28($sp)
	bsr	at9ReadWide
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$0, 80($sp)
	bsr	at9ReadWide
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$0, 36($sp)
	bsr	at9ReadWide
	lw	$4, 36($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	lw	$12, 28($sp)
	bra	.L133
.L277:
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$0, 28($sp)
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$0, 80($sp)
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, $6
	sw	$0, 36($sp)
	bsr	at9Read
	lw	$4, 36($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	lw	$12, 28($sp)
	bra	.L133
.L275:
	lw	$12, 160($sp)
	lb	$1, 1024($12)
	lw	$3, 200($sp)
	add3	$11, $3, $1
	sll3	$0, $11, 2
	sll	$11, 4
	sub	$11, $0
	movu	$4, at9QuadBook
	add3	$2, $4, $11
	lw	$1, 72($sp)
	mov	$4, 1
	mov	$3, 5
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	readRecord
	lb	$2, 2($0)
	lb	$12, 1($0)
	sw	$2, 80($sp)
	lb	$4, 3($0)
	lw	$9, 20($sp)
	lb	$0, 4($0)
	lw	$10, 24($sp)
	bra	.L133
.L200:
	mov	$3, 0
	bra	.L128
.L143:
	lw	$11, 180($sp)
	lw	$6, 168($sp)
	sll	$11, 2
	add3	$4, $6, $11
	sw	$4, 168($sp)
	bra	.L147
.L201:
	mov	$3, 1
	bra	.L128
.L273:
	lw	$1, 72($sp)
	mov	$2, $7
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	sw	$12, 28($sp)
	bsr	at9Read
	lw	$1, 72($sp)
	mov	$2, $7
	sw	$0, 32($sp)
	bsr	at9Read
	lw	$3, 32($sp)
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	lw	$12, 28($sp)
	bra	.L123
.L269:
	movh	$11, %hi(at9UnitCoefficientCounts+12)
	add3	$11, $11, %lo(at9UnitCoefficientCounts+12)
	movu	$1, at9UnitCoefficientCounts-1
	mov	$3, $11
	add3	$10, $1, $10
	nor	$3, $3
	lw	$2, 292($sp)
	mov	$4, 1
	add3	$1, $3, $10
	repeat	$1,.L285
.L117:
	lb	$0, 1028($2)
	bnez	$0, .L116
	lb	$10, 1061($2)
	lb	$0, 1060($2)
	lb	$3, 1059($2)
	min	$3, $10
	mov	$10, $0
	sub	$10, $3
	blti	$10, 2, .L116
	lbu	$10, ($11)
	add	$10, -16
	sltu3	$3, $10, 1
	mov	$10, $5
	sub	$10, $3
	slt3	$0, $0, $10
	bnez	$0, .L116
	sb	$4, 1028($2)
.L116:
.L285:
	add	$2, 1
	add	$11, 1
	# repeat end
.L118:
	lw	$11, 80($sp)
	add3	$6, $11, $6
	lb	$4, ($6)
	bnez	$4, .L119
	lb	$2, 1048($12)
	lb	$1, 1048($9)
	mov	$9, $2
	sub	$9, $1
	blti	$9, 2, .L119
	movu	$0, at9UnitCoefficientCounts
	lw	$11, 216($sp)
	add3	$4, $0, $11
	lbu	$10, -1($4)
	add	$10, -16
	sltu3	$3, $10, 1
	sub	$5, $3
	slt3	$0, $2, $5
	bnez	$0, .L119
	mov	$2, 1
	sb	$2, ($6)
	bra	.L119
.L267:
	lw	$1, 292($sp)
	mov	$0, 0
	mov	$2, 11
	repeat	$2,.L287
.L108:
	lb	$5, 1048($1)
.L287:
	add3	$0, $0, $5
	add	$1, 1
	# repeat end
	mov	$4, 2731 # 0xaab
	mulr	$4, $0
	add3	$5, $4, 16384 # 0x4000
	sra	$5, 15
.L109:
	lw	$6, 216($sp)
	add	$6, -1
	blti	$6, 9, .L110
	lw	$1, 216($sp)
	lw	$3, 292($sp)
	mov	$4, 1
	add	$1, -10
	repeat	$1,.L286
.L113:
	lb	$2, 1055($3)
	lb	$0, 1057($3)
	lb	$10, 1056($3)
	mov	$9, $2
	min	$9, $0
	mov	$12, $10
	sub	$12, $9
	bgei	$12, 3, .L111
	sll	$10, 1
	sub	$10, $0
	sub	$10, $2
	blti	$10, 3, .L112
.L111:
	sb	$4, 1024($3)
.L112:
.L286:
	add	$3, 1
	nop
	# repeat end
	bra	.L110
.L68:
	beqz	$0, .L251
	beqi	$0, 1, .L278
	beqi	$0, 2, .L279
	lw	$9, 292($sp)
	sw	$9, ($sp)
.L252:
	lw	$1, 72($sp)
	lw	$2, 476($sp)
	lw	$3, 480($sp)
	lw	$4, 156($sp)
	bsr	readDistanceFromPrevious.clone.6
	sw	$0, 80($sp)
	bra	.L70
.L162:
	add	$7, 1
	lw	$5, 336($sp)
	add3	$6, $6, 1144 # 0x478
	bne	$7, $5, .L166
.L152:
	lw	$5, 328($sp)
	lw	$4, ($5)
	lw	$6, 12($5)
	sw	$4, 4($5)
	beqz	$6, .L167
	lw	$9, 16($5)
	sw	$9, 4($5)
.L167:
	lw	$1, 72($sp)
	bsr	at9Align
	mov	$6, 0
	bra	.L37
.L251:
	lw	$1, 72($sp)
	lw	$2, 476($sp)
	lw	$3, 292($sp)
	bsr	readDeltaOffset.clone.3
	sw	$0, 80($sp)
	bra	.L70
.L266:
	lw	$12, 328($sp)
	lw	$11, ($12)
	sw	$11, 216($sp)
	bra	.L106
.L262:
	lw	$0, 476($sp)
	lw	$6, ($0)
	add3	$1, $sp, 444 # 0x1bc
	mov	$2, 0
	mov	$3, $6
	sw	$4, 36($sp)
	bsr	memset
	lw	$4, 36($sp)
	blti	$6, 2, .L93
	add3	$11, $sp, 445 # 0x1bd
	add3	$12, $sp, 444 # 0x1bc
	mov	$10, $11
	add3	$9, $12, $6
	nor	$10, $10
	lw	$0, 292($sp)
	add3	$1, $10, $9
	repeat	$1,.L289
.L98:
	lb	$3, 1049($0)
	lb	$2, 1048($0)
	sub	$3, $2
	blti	$3, 1, .L94
	lbu	$2, ($11)
	bgei	$3, 6, .L194
	add	$3, -1
	extub	$3
.L95:
	add3	$3, $3, $2
	sb	$3, ($11)
.L96:
.L289:
	add	$0, 1
	add	$11, 1
	# repeat end
	bra	.L93
.L194:
	mov	$3, 5
	bra	.L95
.L94:
	beqz	$3, .L96
	slt3	$6, $3, -5
	lbu	$10, -1($11)
	mov	$2, 251
	bnez	$6, .L97
	add	$3, 1
	and3	$2, $3, 255
.L97:
	sub	$10, $2
	sb	$10, -1($11)
	bra	.L96
.L261:
	lw	$11, 4($2)
	mov	$6, $12
	lw	$1, 72($sp)
	mov	$2, 5
	min	$6, $11
	bsr	at9Read
	add	$0, -16
	lw	$1, 72($sp)
	mov	$2, 2
	sw	$0, 200($sp)
	bsr	at9Read
	mov	$5, $0
	lw	$1, 72($sp)
	add3	$2, $0, 1
	bsr	at9Read
	lw	$12, 292($sp)
	mov	$1, $5
	sb	$0, 1048($12)
	sll	$1, 4
	sll3	$0, $5, 2
	sub	$1, $0
	movu	$2, at9ScaleFactorBook
	add3	$3, $1, $2
	sw	$3, 168($sp)
	blti	$6, 2, .L187
	lw	$4, 200($sp)
	lb	$1, ($3)
	extub	$4
	lw	$3, 156($sp)
	mov	$9, 0
	mov	$10, 1
	sw	$6, 160($sp)
	sw	$7, 216($sp)
	sw	$1, 180($sp)
	sw	$4, 196($sp)
	lw	$5, 292($sp)
	sw	$9, 80($sp)
	mov	$6, $10
	sw	$8, 220($sp)
	mov	$7, $3
.L81:
	lbu	$8, 1048($5)
	lw	$1, 72($sp)
	lw	$2, 168($sp)
	bsr	readScalar
	add3	$4, $8, $0
	lw	$1, 180($sp)
	and	$4, $1
	sb	$4, 1049($5)
	lb	$9, 1048($5)
	lb	$10, 512($7)
	lw	$12, 196($sp)
	add3	$3, $9, $10
	add3	$2, $12, $3
	extb	$2
	mov	$8, 31
	sltu3	$0, $8, $2
	sb	$2, 1048($5)
	beqz	$0, .L80
	mov	$11, -267 # 0xfef5
	sw	$11, 80($sp)
.L80:
	add	$6, 1
	lw	$3, 160($sp)
	slt3	$0, $6, $3
	add	$5, 1
	add	$7, 1
	bnez	$0, .L81
	mov	$6, $3
	lw	$8, 220($sp)
	lw	$7, 216($sp)
.L79:
	lw	$2, 292($sp)
	lw	$0, 156($sp)
	add3	$5, $6, -1 # 0xffff
	add3	$9, $2, $5
	add3	$11, $0, $5
	lb	$1, 1048($9)
	lb	$4, 512($11)
	lw	$12, 200($sp)
	add3	$10, $1, $4
	add3	$3, $10, $12
	extb	$3
	mov	$2, 31
	sltu3	$0, $2, $3
	sb	$3, 1048($9)
	beqz	$0, .L82
	mov	$3, -267 # 0xfef5
	sw	$3, 80($sp)
.L82:
	lw	$9, 76($sp)
	slt3	$0, $6, $9
	beqz	$0, .L70
	add3	$12, $6, 1048 # 0x418
	lw	$10, 292($sp)
	add3	$5, $10, $12
.L83:
	lw	$1, 72($sp)
	mov	$2, 5
	bsr	at9Read
	sb	$0, ($5)
	add	$6, 1
	lw	$4, 76($sp)
	slt3	$0, $6, $4
	add	$5, 1
	bnez	$0, .L83
	bra	.L70
.L260:
	lw	$6, 292($sp)
	sw	$6, ($sp)
	bra	.L252
.L279:
	lw	$10, 476($sp)
	lw	$11, 16($10)
	lw	$1, 72($sp)
	mov	$2, 5
	sw	$11, 76($sp)
	bsr	at9Read
	add	$0, -16
	lw	$1, 72($sp)
	mov	$2, 2
	sw	$0, 196($sp)
	bsr	at9Read
	mov	$6, $0
	lw	$1, 72($sp)
	add3	$2, $0, 1
	bsr	at9Read
	mov	$5, $6
	lw	$9, 292($sp)
	sb	$0, 1048($9)
	sll	$5, 4
	sll3	$0, $6, 2
	sub	$5, $0
	movu	$2, at9ScaleFactorBook
	add3	$3, $5, $2
	lw	$1, 76($sp)
	sw	$3, 168($sp)
	blti	$1, 2, .L191
	lw	$5, 168($sp)
	lw	$1, 196($sp)
	lb	$3, ($5)
	extub	$1
	mov	$4, 0
	mov	$12, 1
	sw	$7, 200($sp)
	sw	$3, 160($sp)
	sw	$1, 180($sp)
	lw	$6, 344($sp)
	lw	$5, 292($sp)
	sw	$4, 80($sp)
	sw	$8, 204($sp)
	mov	$7, $12
.L90:
	lbu	$8, 1048($5)
	lw	$1, 72($sp)
	lw	$2, 168($sp)
	bsr	readScalar
	add3	$1, $8, $0
	lw	$3, 160($sp)
	and	$1, $3
	sb	$1, 1049($5)
	lb	$4, 1048($6)
	lb	$12, 1048($5)
	lw	$10, 180($sp)
	add3	$9, $4, $12
	add3	$2, $10, $9
	extb	$2
	mov	$8, 31
	sltu3	$0, $8, $2
	sb	$2, 1048($5)
	beqz	$0, .L89
	mov	$11, -267 # 0xfef5
	sw	$11, 80($sp)
.L89:
	add	$7, 1
	lw	$2, 76($sp)
	slt3	$0, $7, $2
	add	$5, 1
	add	$6, 1
	bnez	$0, .L90
	lw	$8, 204($sp)
	lw	$7, 200($sp)
.L88:
	lw	$2, 76($sp)
	lw	$0, 344($sp)
	add	$2, -1
	lw	$6, 292($sp)
	add3	$11, $0, $2
	add3	$10, $6, $2
	lb	$1, 1048($11)
	lb	$3, 1048($10)
	lw	$12, 196($sp)
	add3	$4, $1, $3
	add3	$9, $4, $12
	extb	$9
	mov	$5, 31
	sltu3	$0, $5, $9
	sb	$9, 1048($10)
	beqz	$0, .L70
	mov	$5, -267 # 0xfef5
	sw	$5, 80($sp)
	bra	.L70
.L278:
	lw	$9, 476($sp)
	lw	$11, 16($9)
	lw	$1, 72($sp)
	mov	$2, 2
	sw	$11, 80($sp)
	bsr	at9Read
	mov	$2, $0
	mov	$3, $0
	sll	$2, 2
	sll	$3, 4
	sub	$3, $2
	movu	$5, at9ScaleFactorSignedBook
	add3	$1, $3, $5
	lw	$6, 80($sp)
	sw	$1, 76($sp)
	blti	$6, 1, .L190
	mov	$10, 0
	sw	$7, 168($sp)
	lw	$5, 292($sp)
	lw	$6, 344($sp)
	sw	$8, 172($sp)
	mov	$7, $10
.L86:
	lbu	$8, 1048($6)
	lw	$1, 72($sp)
	lw	$2, 76($sp)
	bsr	readScalar
	add3	$4, $8, $0
	and3	$12, $4, 0x1f
	sb	$12, 1048($5)
	add	$7, 1
	lw	$8, 80($sp)
	slt3	$0, $7, $8
	add	$6, 1
	add	$5, 1
	bnez	$0, .L86
	mov	$6, 0
	lw	$8, 172($sp)
	lw	$7, 168($sp)
	sw	$6, 80($sp)
	bra	.L70
.L199:
	lw	$5, 168($sp)
	bra	.L139
.L249:
	lw	$6, 80($sp)
	bra	.L37
.L259:
	lw	$5, 476($sp)
	lw	$6, 16($5)
	lw	$1, 72($sp)
	mov	$2, 2
	sw	$6, 76($sp)
	bsr	at9Read
	add	$0, 2
	sw	$0, 168($sp)
	blti	$0, 5, .L72
	lw	$4, 76($sp)
	blti	$4, 1, .L184
	lw	$5, 292($sp)
	mov	$6, 0
.L73:
	lw	$1, 72($sp)
	mov	$2, 5
	bsr	at9Read
	sb	$0, 1048($5)
	add	$6, 1
	lw	$1, 76($sp)
	slt3	$0, $6, $1
	add	$5, 1
	bnez	$0, .L73
	mov	$11, 0
	sw	$11, 80($sp)
	bra	.L70
.L169:
	lw	$6, 332($sp)
	beqi	$6, 1, .L49
	mov	$1, 0
	sw	$1, 540($sp)
	mov	$6, -1 # 0xffff
	bra	.L50
.L183:
	mov	$2, 0
	bra	.L57
.L49:
	mov	$0, 0
	lw	$1, 72($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	sw	$0, 540($sp)
	bsr	at9ReadBit
	lw	$1, 72($sp)
	sw	$0, 540($sp)
	bsr	at9ReadBit
	lw	$9, 20($sp)
	lw	$10, 24($sp)
	beqz	$0, .L280
	lw	$6, 8($5)
	add3	$11, $sp, 412 # 0x19c
	add3	$3, $11, $6
	add3	$2, $3, 76
	sw	$8, 84($sp)
	sw	$7, 80($sp)
	mov	$8, $2
	bra	.L51
.L52:
	lw	$1, 72($sp)
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	bsr	at9ReadBit
	sb	$0, ($8)
	add	$6, 1
	add	$8, 1
	lw	$10, 24($sp)
	lw	$9, 20($sp)
.L51:
	lw	$7, ($5)
	slt3	$0, $6, $7
	bnez	$0, .L52
	lw	$8, 84($sp)
	lw	$7, 80($sp)
	mov	$6, 2
	bra	.L50
.L190:
	mov	$4, 0
	sw	$4, 80($sp)
	bra	.L70
.L187:
	mov	$5, 0
	sw	$5, 80($sp)
	bra	.L79
.L280:
	lw	$3, ($5)
	add3	$1, $sp, 488 # 0x1e8
	mov	$2, 0
	sw	$9, 20($sp)
	sw	$10, 24($sp)
	mov	$6, 2
	bsr	at9Memset
	lw	$10, 24($sp)
	lw	$9, 20($sp)
	bra	.L50
.L184:
	mov	$10, 0
	sw	$10, 80($sp)
	bra	.L70
.L72:
	lw	$1, 72($sp)
	mov	$2, 5
	bsr	at9Read
	mov	$12, 0
	mov	$3, $7
	lw	$5, 292($sp)
	mov	$6, 0
	sw	$12, 80($sp)
	mov	$4, $8
	mov	$7, $0
.L74:
	lw	$9, 76($sp)
	slt3	$0, $6, $9
	beqz	$0, .L281
	lw	$1, 72($sp)
	lw	$2, 168($sp)
	sw	$3, 32($sp)
	sw	$4, 36($sp)
	bsr	at9Read
	add3	$3, $0, $7
	extb	$3
	sb	$3, 1048($5)
	slt3	$8, $3, 32
	lw	$4, 36($sp)
	lw	$3, 32($sp)
	bnez	$8, .L75
	mov	$10, -267 # 0xfef5
	sw	$10, 80($sp)
.L75:
	add	$6, 1
	add	$5, 1
	bra	.L74
.L281:
	mov	$8, $4
	mov	$7, $3
	bra	.L70
.L60:
	beqz	$3, .L59
	add3	$6, $1, -1 # 0xffff
	mov	$5, $3
	mov	$1, $12
	slt3	$0, $12, $2
	nor	$5, $5
	sub	$1, $2
	bnez	$0, .L243
	movh	$3, 0x8000
	beq	$12, $3, .L243
.L246:
	add	$1, 1
.L64:
	add	$1, -1
	bnez	$1, .L65
	bra	.L59
.L65:
	lh	$3, ($11)
	mulr	$3, $5
	add3	$0, $sp, 412 # 0x19c
	sra	$3, 10
	mov	$12, $6
	add3	$0, $0, $2
	sub	$12, $3
	sb	$12, ($0)
	add	$2, 1
	add	$11, 2
	bra	.L64
.L243:
	mov	$1, 0
	bra	.L246
.L268:
	mov	$5, 0
	bra	.L109
.L150:
	lw	$1, 540($sp)
	mov	$5, 1144 # 0x478
	mov	$12, $1
	lw	$2, 348($sp)
	mulr	$12, $5
	lw	$3, 476($sp)
	add3	$12, $12, $2
	beqz	$1, .L153
	mov	$5, 0
.L153:
	lw	$10, 8($3)
	sll3	$0, $10, 1
	add3	$4, $sp, 412 # 0x19c
	lw	$6, ($3)
	movu	$3, at9UnitCoefficientIndex
	lw	$9, 348($sp)
	add3	$11, $0, $3
	add3	$0, $4, $10
	add3	$5, $9, $5
	add3	$4, $0, 76
.L154:
	slt3	$0, $10, $6
	beqz	$0, .L160
	lhu	$3, ($11)
	lhu	$7, 2($11)
	slt3	$0, $3, $7
	add	$10, 1
	beqz	$0, .L155
	sub	$7, $3
	mov	$1, $3
	mov	$3, $7
	sll	$3, 2
	sll	$1, 2
	add	$3, -4
	add3	$2, $5, $1
	lb	$9, ($4)
	add3	$1, $12, $1
	srl	$3, 2
	repeat	$3,.L284
.L158:
	beqz	$9, .L156
	lw	$7, ($1)
	neg	$0, $7
.L157:
	sw	$0, ($2)
.L284:
	add	$1, 4
	add	$2, 4
	# repeat end
.L155:
	add	$11, 2
	add	$4, 1
	bra	.L154
.L156:
	lw	$0, ($1)
	bra	.L157
.L276:
	mov	$1, 0
	bra	.L247
.L191:
	mov	$6, 0
	sw	$6, 80($sp)
	bra	.L88
	.size	at9DecodeBlock, .-at9DecodeBlock
	.ident	"GCC: (GNU) 4.5.4"
