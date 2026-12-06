/* spitest v11: FTM5 chip-id via single 8-byte transfer (PIO). cmd 0x87 + addr 0x0 + dummy + 2 read bytes.
 * Modes 0 and 2. Reset GPIO20 low->high. Scan RX[6..7] for 0x36 0x5x. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <glob.h>
#include <linux/spi/spidev.h>

#define TB 0xf100000UL
static volatile uint32_t *tl; static int spifd;
static void gdir(void){ tl[0x14000/4]=0x2c0; }
static void g20(int h){ if(h) tl[0x14000/4+1]|=2u; else tl[0x14000/4+1]&=~2u; }
static uint32_t g21(void){ return tl[0x15000/4+1]&1u; }

static void rd(uint8_t mode, uint32_t addr, const char *tag){
	uint8_t tx[8], rx[8]; struct spi_ioc_transfer tr; int r;
	memset(tx,0,sizeof tx); memset(rx,0xEE,sizeof rx);
	tx[0]=0x87; tx[1]=(addr>>24)&0xff; tx[2]=(addr>>16)&0xff; tx[3]=(addr>>8)&0xff; tx[4]=addr&0xff;
	ioctl(spifd,SPI_IOC_WR_MODE,&mode);
	memset(&tr,0,sizeof tr); tr.tx_buf=(unsigned long)tx; tr.rx_buf=(unsigned long)rx; tr.len=8; tr.speed_hz=1000000; tr.bits_per_word=8;
	r=ioctl(spifd,SPI_IOC_MESSAGE(1),&tr);
	printf("%s m%d a%08x r=%d RX:",tag,mode,addr,r);
	for(int i=0;i<8;i++) printf(" %02x",rx[i]);
	printf("  ID=%02x%02x%s\n", rx[6],rx[7], (rx[6]==0x36&&(rx[7]&0xf0)==0x50)?" <==OK":"");
}

int main(void){
	int mfd=open("/dev/mem",O_RDWR); if(mfd<0)return 1;
	tl=mmap(0,0x100000,PROT_READ|PROT_WRITE,MAP_SHARED,mfd,TB); if(tl==MAP_FAILED)return 1;
	{ glob_t g; if(glob("/dev/spidev*",0,0,&g))return 1; spifd=open(g.gl_pathv[0],O_RDWR); if(spifd<0)return 1; }
	uint8_t bits=8; ioctl(spifd,SPI_IOC_WR_BITS_PER_WORD,&bits);
	gdir(); g20(0); usleep(100000); printf("rstL G21=%u\n",g21());
	g20(1); usleep(60000); printf("rstH G21=%u\n",g21());
	for(int k=0;k<3;k++){ rd(0,0x0,"id"); rd(2,0x0,"id"); }
	rd(0,0x0,"id"); usleep(30000); rd(0,0x0,"id2");
	printf("DONE\n");
	return 0;
}
