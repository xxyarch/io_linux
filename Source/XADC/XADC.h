#pragma once

#define  XADC_RESET           0x000

#define  XADC_TEMP_CUR        0x200
#define  XADC_VINT_CUR        0x204
#define  XADC_VAUX_CUR        0x208
#define  XADC_VBRAM_CUR       0x218

#define  XADC_CALIB_A_SUPPLY  0x220
#define  XADC_CALIB_A_ADC     0x224

#define  XADC_TEMP_MAX        0x280
#define  XADC_VINT_MAX        0x284
#define  XADC_VAUX_MAX        0x288
#define  XADC_VBRAM_MAX       0x28C
						      
#define  XADC_TEMP_MIN        0x290
#define  XADC_VINT_MIN        0x294
#define  XADC_VAUX_MIN        0x298
#define  XADC_VBRAM_MIN       0x29C

class XADC
{
public:
	XADC(volatile unsigned int * base_ptr = nullptr) :base(base_ptr) {};
	~XADC() {};
	enum vtype { MIN = 0, CUR = 1, MAX = 2 };

	void SetBaseAddress(unsigned int * base_addr) { base = base_addr; };
	void Reset() { WriteReg(XADC_RESET, 0x0000000A); };
	double GetTemp(vtype a);
	double GetVint(vtype a);
	double GetVaux(vtype a);
	double GetVbram(vtype a);

private:
	unsigned int ReadReg(unsigned int offset) { return base[offset >> 2]; };
	void WriteReg(unsigned int offset, unsigned int value) { base[offset >> 2] = value; };

	volatile unsigned int * base;
};

#define  SYSMON_RESET           0x000
#define  SYSMON_TEMP_CUR        0xC00
#define  SYSMON_VINT_CUR        0xC04
#define  SYSMON_VAUX_CUR        0xC08
#define  SYSMON_VBRAM_CUR       0xC18
#define  SYSMON_CALIB_A_SUPPLY  0xC20
#define  SYSMON_CALIB_A_ADC     0xC24
#define  SYSMON_TEMP_MAX        0xC80
#define  SYSMON_VINT_MAX        0xC84
#define  SYSMON_VAUX_MAX        0xC88
#define  SYSMON_VBRAM_MAX       0xC8C
#define  SYSMON_TEMP_MIN        0xC90
#define  SYSMON_VINT_MIN        0xC94
#define  SYSMON_VAUX_MIN        0xC98
#define  SYSMON_VBRAM_MIN       0xC9C

class SYSMON
{
public:
	SYSMON(unsigned int * base_ptr = nullptr) :base(base_ptr) {};
	~SYSMON() {};

	enum vtype { MIN = 0, CUR = 1, MAX = 2 };

	void SetBaseAddress(volatile unsigned int * base_addr) { base = base_addr; };
	void Reset() { WriteReg(SYSMON_RESET, 0x0000000A); };
	double GetTemp(vtype a);
	double GetVint(vtype a);
	double GetVaux(vtype a);
	double GetVbram(vtype a);
private:
	unsigned int ReadReg(unsigned int offset) { return base[offset >> 2]; };
	void WriteReg(unsigned int offset, unsigned int value) { base[offset >> 2] = value; };

	volatile unsigned int * base;
};

















