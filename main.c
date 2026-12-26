#include <stdio.h>
#include <stdint.h>

//--------------------------- CPU structure ----------------------------------


struct CPU{
char A; // accumualtor
char PS; // processor status
//char *P = &PS;
short PC; //program counter
char S,X,Y; // S is the stack pointer 
uint8_t memory[65536]; //memory limited to 64KB
}cpu;//"cpu" is the global CPU instance.



//----------------------------- end of CPU --------------------------



// representing status flags of PS:
// we want to set individual bit on or off
//  carry|zero|interrupt|decimal|break| - |overflow|negative
//  0    | 1  |   2      |  3    | 4  | 5 |   6    |  7
//flag masks:
const uint8_t flagc = 0x01;// 1<<0 = 00000001 = 0x01
const uint8_t flagz = 0x02;// 1<<1 = 00000010 = 0x02
const uint8_t flagi = 0x04; //1<<2 = 00000100 = 0x04
const uint8_t flagd = 0x08; //1<<3 = 00001000 = 0x08
const uint8_t flagb = 0x10; //1<<4 = 00010000 = 16 = 0x10
const uint8_t flago = 0x40; // 1<<6 = 01000000 = 0x40
const uint8_t flagn = 0x80; //1<<7 = 10000000 = 0x80
//function for setting the bits in P
void setps(int flag, bool on){
	if(on){ cpu.PS = cpu.PS | flag;}
	//if(on) cpu.PS = cpu.PS | (1U<<bitpos);
	//else cpu.PS = cpu.PS & ~(1U<<bitpos);
	else {cpu.PS = cpu.PS & (uint8_t)~(flag);}
}
//function for toggling bits
void toggleps(int bitpos){ cpu.PS = cpu.PS ^ (1U<<bitpos);}
//to see the value of flag
bool getflag(uint8_t flag){
	bool val = (bool)(cpu.PS & flag);
	return val;
}
	



//implement reset
void reset(){
	uint8_t low,high;
	low = cpu.memory[0xFFFC];
	high = cpu.memory[0xFFFD];
	cpu.PC = (uint16_t)low | (uint16_t)(high<<8);
	cpu.S = 0xFD;
	cpu.PS = 0x24;//interrupt flag and bit 5 are set;(bit 5 is always set to 1(unused).
	cpu.A=cpu.X=cpu.Y=0;
}

uint8_t fetch(uint16_t address){
	/*uint8_t low = memory[pc];
	uint8_t high=memory[pc+1];
	uint16_t instruction = (uint16_t)low | (uint16_t)(high<<8);*/
	uint8_t addr = cpu.memory[address];
	return addr;
}




//----------------------------------------addressing modes------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------

//immeadeate
uint16_t imm_addr(void){return cpu.PC++;};
uint16_t abs_addr(void){
	uint8_t low = cpu.memory[cpu.PC];
	cpu.PC++;
	uint8_t high = cpu.memory[cpu.PC];
	cpu.PC++;
	uint16_t address = (uint16_t)low | (uint16_t)(high<<8);
	return address;
}
uint16_t zeropage_addr(void){
	uint8_t high = cpu.memory[cpu.PC];
	cpu.PC++;
	uint16_t address = (uint16_t) 0x00 | (uint16_t)(high<<8);
	return address;
}


//indexed absolute X
uint16_t absx_addr(void){
	uint16_t base = abs_addr();
	uint16_t address = (uint16_t)(base + cpu.X);
	return address;
}
//indexed absolute Y
uint16_t absy_addr(void){
	uint16_t base = abs_addr();
	uint16_t address = (uint16_t)(base + cpu.Y);
	return address;
}

//indexed zeropage X
uint16_t zeropagex_addr(void){
	uint16_t base = zeropage_addr();
	uint16_t address = (uint16_t)(base + cpu.X);
	return address;
}


//indexed zeropage Y
uint16_t zeropagey_addr(void){
	uint16_t base = zeropage_addr();
	uint16_t address = (uint16_t)(base + cpu.Y);
	return address;
}

//indirect addressing
uint16_t indr_addr(void){
	uint16_t jmpaddr = abs_addr();
	uint8_t low = cpu.memory[jmpaddr++];
	uint8_t high = cpu.memory[jmpaddr];
	uint16_t address= (uint16_t)low|(uint16_t)(high<<8);
	return address;
}

//indirect zeropage X
//adds X before zeropage indexing 
uint16_t indrx_addr(void){
	uint16_t firstbyte = cpu.memory[cpu.PC++];

	firstbyte = (uint8_t)(firstbyte + cpu.X);
	firstbyte = (uint16_t)((0x00 << 8) | firstbyte);
	uint8_t low = cpu.memory[firstbyte++];
	uint8_t high = cpu.memory[firstbyte];
	uint16_t address= (uint16_t)low|(uint16_t)(high<<8);
	return address;
}

//indirect zeropage Y
//adds Y after zeropage indexed address
uint16_t indry_addr(void){
	
	uint16_t firstbyte = cpu.memory[cpu.PC++];
	firstbyte = (uint16_t)(firstbyte | (0x00<<8));

	uint8_t low = cpu.memory[firstbyte++];
	uint8_t high = cpu.memory[firstbyte];

	uint16_t address= (uint16_t)low|(uint16_t)(high<<8);
	address = address + cpu.Y;

	return address;
}

//relative mode
uint16_t rel_addr(void){
	int8_t offset = (int8_t) cpu.memory[cpu.PC++];
	uint16_t address = (uint16_t)(cpu.PC + offset);
	return address;
}
//----------------------------------------------end of addressing modes------------------------------------------

//---------------------------------------------instruction functions-------------------------------------------------------------

void adc( uint16_t addr){
	uint8_t m = fetch(addr);
	uint8_t c = (uint8_t)getflag(flagc);
	uint16_t sum = (uint16_t)cpu.A + c + m;
	setps(flagc,sum>0xFF);//set carry flag is sum > 0xFF else reset it
	uint8_t result = (uint8_t)sum;
	setps(flagz,result==0);//set zero flag or reset if not 
	//implement overflow flag
	// 7th bit is considered the sign bit, if the value is intended to be signed.
	// overflow flag is 1 if the value is more than 127 or less than -127, (thats the range in 8  bit represnt)
	// but due to twos complement it wraps around to other side. only if both operand were the same sign can pull this off, a positive and a negative operand cannot do this overflow.
	// therefore to check wheather overflow happened we can do two things:
	// check if both the operand have the same sign ANNND the result of the operation have to be opposite signs
	// for checking if operand are same sign: ~(cpu.A ^ m) & 0x80
	// for checking if result is opposite of the operand: (cpu.A ^ result) & 0x80
	// 0x80 represent the 7th bit: 1000000
	// so grouping them:
	bool overflow = (bool)((~(cpu.A ^ m) & 0x80) & ((cpu.A ^ result) & 0x80));
	setps(flago,overflow);
	//implement negatiev flag
	// negative flag only care if the result in accumulator is negative(7th bit is 1)
	cpu.A = result;
	bool negative = (bool)(~(cpu.A ^ 0x80));
	setps(flagn,negative);
}




//------------------------------------------------------------------------------------------------------------------------------


//instruction datatype
typedef struct{
	const char *name;
	void (*op)(uint16_t func);
	uint16_t (*addrmode)(void);
	uint8_t cycles;
}instruction;

instruction table[256]={
	//ADC
	[0x65]={"ADC",adc,zeropage_addr,3},
	[0x75]={"ADC",adc,zeropagex_addr,4},
	[0x6D]={"ADC",adc,abs_addr,2},
	[0x7D]={"ADC",adc,absx_addr,2},
	[0x79]={"ADC",adc,absy_addr,2},
	[0x61]={"ADC",adc,indrx_addr,2},
	[0x71]={"ADC",adc,indry_addr,2},
	[0x69]={"ADC",adc,imm_addr,2},

	[0x69]={"ADC",adc,imm_addr,2},
};

int main(void){

}

