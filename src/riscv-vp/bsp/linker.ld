OUTPUT_ARCH( "riscv" )
ENTRY(_start)

MEMORY {
	SRAM (rwx): ORIGIN = 0x00000000, LENGTH = 1M
	MMIO (rw ): ORIGIN = 0x02000000, LENGTH = 64K
	HTIF (rw ): ORIGIN = 0x02010000, LENGTH = 4K
}

SECTIONS
{
	/* Platform vector tables */
	.vectors 0x00000000 :
	{
		PROVIDE(irq_vector_tab = .);
		. += 256 * 4;
		PROVIDE(exc_vector_tab = .);
		. += 32 * 4;
	} > SRAM

	.text :
	{
		PROVIDE(__text_start = .);

		*(.text)
		
		. = ALIGN(8);
		PROVIDE(__text_end = . );
	} > SRAM


	.rodata ALIGN(0x1000) :
	{
		PROVIDE(__rodata_start = .);

		*(.rodata .rodata.*)
		
		. = ALIGN(8);
		PROVIDE(__rodata_end = .);
	} > SRAM


	.data ALIGN(0x1000) :
	{
		PROVIDE(__data_start = .);

		*(.data)
		*(.data.*)
		*(*.data)
		
		. = ALIGN(4);
		PROVIDE(__data_end = . );
	} > SRAM


	.bss ALIGN(0x1000) :
	{
		PROVIDE(__bss_start = .);

		*(.bss)
		*(.bss.*)
		
		. = ALIGN(4);
		PROVIDE(__bss_end = . );
	} > SRAM


	.stack (NOLOAD) : AT(ORIGIN(SRAM) + LENGTH(SRAM) - 8K)
	{
		. += 8K;
		PROVIDE(__stack_top = . );
	} > SRAM


	.mmio (NOLOAD) : AT(ORIGIN(MMIO))
	{ 
		*(.mmio) 
	} > MMIO

	.htif (NOLOAD) : AT(ORIGIN(HTIF))
	{ 
		PROVIDE(__htif_base_addr = ORIGIN(HTIF)); 
		*(.htif) 
	} > HTIF


}

