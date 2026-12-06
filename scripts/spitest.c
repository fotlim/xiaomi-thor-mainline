/* spitest v10: FTM5 read via write-then-read (SPI_IOC_MESSAGE with 2 transfers, CS held).
 * tx1 = {0x87, addr[4]}; tx2 = dummy, rx2 = read data (chip id). Try modes 0 and 2. */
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
static void g20dir(void){ tl[0x14000/4]=0x2c0; }
static void g20(int h){ if(h) tl[0x14000/4+1]|=2u; else tl[0x14000/4+1]&=~2u; }
static uint32_t g21(void){ return tl[0x15000/4+1]&1u; }

static void wr_rd(uint8_t mode, uint32_t addr, const char *tag){
	uint8_t cmd[5], dummy[16], rx[16];
	struct spi_ioc_transfer tr[2]; int r;
	cmd[0]=0x87; cmd[1]=(addr>>24)&0xff; cmd[2]=(addr>>16)&0xff; cmd[3]=(addr>>8)&0xff; cmd[4]=addr&0xff;
	memset(dummy,0,sizeof dummy); memset(rx,0xEE,sizeof rx);
	ioctl(spifd,SPI_IOC_WR_MODE,&mode);
	memset(tr,0,sizeof tr);
	tr[0].tx_buf=(unsigned long)cmd; tr[0].len=5; tr[0].speed_hz=1000000; tr[0].bits_per_word=8; tr[0].cs_change=0;
	tr[1].tx_buf=(unsigned long)dummy; tr[1].rx_buf=(unsigned long)rx; tr[1].len=16; tr[1].speed_hz=1000000; tr[1].bits_per_word=8;
	r=ioctl(spifd,SPI_IOC_MESSAGE(2),tr);
	printf("%s m%d a%08x r=%d RX:",tag,mode,addr,r);
	int hit=-1; for(int i=0;i<15;i++) if(rx[i]==0x36&&(rx[i+1]&0xf0)==0x50) hit=i;
	for(int i=0;i<16;i++) printf(" %02x",rx[i]);
	if(hit>=0) printf("  <==CHIPID@%d",hit);
	printf("\n");
}

int main(void){
	int mfd=open("/dev/mem",O_RDWR); if(mfd<0)return 1;
	tl=mmap(0,0x100000,PROT_READ|PROT_WRITE,MAP_SHARED,mfd,TB); if(tl==MAP_FAILED)return 1;
	{ glob_t g; if(glob("/dev/spidev*",0,0,&g))return 1; spifd=open(g.gl_pathv[0],O_RDWR); if(spifd<0)return 1; }
	uint8_t bits=8; ioctl(spifd,SPI_IOC_WR_BITS_PER_WORD,&bits);
	g20dir(); g20(0); usleep(100000); printf("rstL G21=%u\n",g21());
	g20(1); usleep(60000); printf("rstH G21=%u\n",g21());
	wr_rd(0,0x00000000,"id");
	wr_rd(2,0x00000000,"id");
	wr_rd(0,0x20000000,"id2");
	wr_rd(1,0x00000000,"id");
	wr_rd(3,0x00000000,"id");
	printf("DONE\n");
	return 0;
}
