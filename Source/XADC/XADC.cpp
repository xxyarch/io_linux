#include"XADC.h"

double XADC::GetTemp(vtype a) 
{
	unsigned int addr = 0;
	switch (a)
	{
	case XADC::MIN:
		addr = XADC_TEMP_MIN;
		break;
	case XADC::CUR:
		addr = XADC_TEMP_CUR;
		break;
	case XADC::MAX:
		addr = XADC_TEMP_MAX;
		break;
	default:
		addr = XADC_TEMP_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 4;
	data &= 0xFFF;
	return ((data*503.975) / 4096) - 273.15;
}

double XADC::GetVint(vtype a)
{
	unsigned int addr = 0;
	switch (a)
	{
	case XADC::MIN:
		addr = XADC_VINT_MIN;
		break;
	case XADC::CUR:
		addr = XADC_VINT_CUR;
		break;
	case XADC::MAX:
		addr = XADC_VINT_MAX;
		break;
	default:
		addr = XADC_VINT_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 4;
	data &= 0xFFF;
	return (data / 4096.0)*3.0;
}
double XADC::GetVaux(vtype a)
{
	unsigned int addr = 0;
	switch (a)
	{
	case XADC::MIN:
		addr = XADC_VAUX_MIN;
		break;
	case XADC::CUR:
		addr = XADC_VAUX_CUR;
		break;
	case XADC::MAX:
		addr = XADC_VAUX_MAX;
		break;
	default:
		addr = XADC_VAUX_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 4;
	data &= 0xFFF;
	return (data / 4096.0)*3.0;
}
double XADC::GetVbram(vtype a)
{
	unsigned int addr = 0;
	switch (a)
	{
	case XADC::MIN:
		addr = XADC_VBRAM_MIN;
		break;
	case XADC::CUR:
		addr = XADC_VBRAM_CUR;
		break;
	case XADC::MAX:
		addr = XADC_VBRAM_MAX;
		break;
	default:
		addr = XADC_VBRAM_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 4;
	data &= 0xFFF;
	return (data / 4096.0)*3.0;
}

double SYSMON::GetTemp(vtype a)
{
	unsigned int addr = 0;
	switch (a)
	{
	case SYSMON::MIN:
		addr = SYSMON_TEMP_MIN;
		break;
	case SYSMON::CUR:
		addr = SYSMON_TEMP_CUR;
		break;
	case SYSMON::MAX:
		addr = SYSMON_TEMP_MAX;
		break;
	default:
		addr = SYSMON_TEMP_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 6;
	unsigned short calib = ReadReg(SYSMON_CALIB_A_ADC) >> 6;
	data &= 0x3FF;
	calib &= 0x3FF;
	data -= calib;
	data &= 0x3FF;
	//return ((data*509.3140064) / 1024) - 280.23087870; // SYSMON4 internal reference
	//return ((data*501.3743) / 1024) - 273.6777;        // SYSMON1 internal reference
	return ((data*507.5921310) / 1024) - 279.42657680; // SYSMON4 external reference
	//return ((data*502.9098) / 1024) - 273.8195;        // SYSMON1 external reference
}

double SYSMON::GetVint(vtype a)
{
	unsigned int addr = 0;
	switch (a)
	{
	case SYSMON::MIN:
		addr = SYSMON_VINT_MIN;
		break;
	case SYSMON::CUR:
		addr = SYSMON_VINT_CUR;
		break;
	case SYSMON::MAX:
		addr = SYSMON_VINT_MAX;
		break;
	default:
		addr = SYSMON_VINT_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 6;
	data &= 0x3FF;
	return (data / 1024.0)*3.0;
}
double SYSMON::GetVaux(vtype a)
{
	unsigned int addr = 0;
	switch (a)
	{
	case SYSMON::MIN:
		addr = SYSMON_VAUX_MIN;
		break;
	case SYSMON::CUR:
		addr = SYSMON_VAUX_CUR;
		break;
	case SYSMON::MAX:
		addr = SYSMON_VAUX_MAX;
		break;
	default:
		addr = SYSMON_VAUX_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 6;
	data &= 0x3FF;
	return (data / 1024.0)*3.0;
}
double SYSMON::GetVbram(vtype a)
{
	unsigned int addr = 0;
	switch (a)
	{
	case SYSMON::MIN:
		addr = SYSMON_VBRAM_MIN;
		break;
	case SYSMON::CUR:
		addr = SYSMON_VBRAM_CUR;
		break;
	case SYSMON::MAX:
		addr = SYSMON_VBRAM_MAX;
		break;
	default:
		addr = SYSMON_VBRAM_CUR;
		break;
	}
	unsigned short data = ReadReg(addr) >> 6;
	data &= 0x3FF;
	return (data / 1024.0)*3.0;
}