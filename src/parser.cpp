
#include "parser.h"
#include <iostream>
using namespace std;

int ParserName::tof_parser(void* pkgs, uint8_t* msg, uint16_t len)
{
	auto pkg = (tofpkg*)pkgs;
	pkg->dis.store(u8tou16(msg[3], msg[4]), mo);
	pkg->strength.store(u8tou16(msg[5], msg[6]), mo);
	//cout << "dis:" << "\t" << pkg->dis.load() << endl;
	//cout << "str:" << "\t" << pkg->strength.load() << endl;
	return 0;
}

int ParserName::coder_parser(void* pkgs, uint8_t* msg, uint16_t len)
{
	uint32_t numout;
	auto pkg = (coderpkg*)pkgs;
	switch (msg[1])
	{
	case 0x03:
		
		numout = u8tou32(msg[3], msg[4], msg[5], msg[6]);
		pkg->turns.store(numout / res - 128, mo);
		pkg->degs.store(numout / res - 128 >= 0 ? ((numout % res) * degres) : ((numout % res) * degres - 360.0), mo);
		//cout << "turns:" << "\t" << pkg->turns.load() << endl;
		//cout << "degs:" << "\t" << pkg->degs.load() << endl;
		return 0;
	case 0x06:

		if (msg[3] == 0x03) 
		{
			pkg->turns.store(0, mo);
			pkg->degs.store(0, mo);
			return 1;
		}
		else
		{
			return 2;
		}
		
	default:
		break;
	}
	return -1;
}

int ParserName::radar_parser(void* pkgs, uint8_t* msg, uint16_t len)
{
	auto pkg = (radarpkg*)pkgs;

	pkg->dis1.store(u8tou16(msg[3], msg[4]), mo);
	pkg->dis2.store(u8tou16(msg[5], msg[6]), mo);
	pkg->dis3.store(u8tou16(msg[7], msg[8]), mo);
	pkg->dis4.store(u8tou16(msg[9], msg[10]), mo);

	//cout << "dis1:" << "\t" << pkg->dis1.load() << "mm" << endl;
	//cout << "dis2:" << "\t" << pkg->dis2.load() << "mm" << endl;
	//cout << "dis3:" << "\t" << pkg->dis3.load() << "mm" << endl;
	//cout << "dis4:" << "\t" << pkg->dis4.load() << "mm" << endl;
	return 0;
}



#define u2tofloat(x,y) (((int32_t)x << 8) + (int32_t)y)/100.0f
#define u2tofloats(x,y) (((int32_t)( x & 0x7F) << 8) + (int32_t)y)/100.0f
#define u4tofloat(u,v,w,x) (((int32_t)u << 24) + ((int32_t)v<<16) + ((int32_t)w<<8) + (int32_t)x)/100.0f

int ParserName::battery_parser(void* pkgs, uint8_t* msg, uint16_t len)
{
	auto pkg = (batterypkg*)pkgs;
	if (msg[1] == 0x04)
	{
		if (msg[2] == 0x08)
		{
			pkg->arrv.store(u2tofloat(msg[3], msg[4]), mo);
			pkg->arrc.store(u2tofloat(msg[5], msg[6]), mo);
			pkg->arrw.store(u4tofloat(msg[7], msg[8], msg[9], msg[10]), mo);
		}
		else if (msg[2] == 0x10)
		{
			pkg->loadv.store(u2tofloat(msg[3], msg[4]), mo);
			pkg->loadc.store(u2tofloat(msg[5], msg[6]), mo);
			pkg->loadw.store(u4tofloat(msg[7], msg[8], msg[9], msg[10]), mo);

			pkg->battemper.store((msg[11] >> 7) == 1 ? -u2tofloats(msg[11], msg[12]) : u2tofloat(msg[11], msg[12]), mo);
			pkg->equtemper.store((msg[13] >> 7) == 1 ? -u2tofloats(msg[13], msg[14]) : u2tofloat(msg[13], msg[14]), mo);

			pkg->batperc.store(u2tofloat(msg[15], msg[16]) * 100.0f, mo);
			pkg->levelv.store(u2tofloat(msg[17], msg[18]), mo);
		}
		else if (msg[2] == 0x20)
		{
			pkg->usekwhday.store(u4tofloat(msg[3], msg[4], msg[5], msg[6]), mo);
			pkg->usekwhmonth.store(u4tofloat(msg[7], msg[8], msg[9], msg[10]), mo);
			pkg->usekwhyear.store(u4tofloat(msg[11], msg[12], msg[13], msg[14]), mo);
			pkg->usekwhtotal.store(u4tofloat(msg[15], msg[16], msg[17], msg[18]), mo);
			pkg->chargekwhday.store(u4tofloat(msg[19], msg[20], msg[21], msg[22]), mo);
			pkg->chargekwhmonth.store(u4tofloat(msg[23], msg[24], msg[25], msg[26]), mo);
			pkg->chargekwhyear.store(u4tofloat(msg[27], msg[28], msg[29], msg[30]), mo);
			pkg->chargekwhtotal.store(u4tofloat(msg[31], msg[32], msg[33], msg[34]), mo);
		}
		else if (msg[2] == 0x06)
		{
			pkg->batv.store(u2tofloat(msg[3], msg[4]), mo);
			pkg->batc.store(u4tofloat(msg[5], msg[6], msg[7], msg[8]), mo);
		}
		else if (msg[2] == 0x04)
		{
			pkg->code3201.store((uint16_t)(msg[3] & 0x3F) << 8 | (uint16_t)(msg[4] & 0xF3), mo);
			pkg->code3202.store((uint16_t)(msg[5]) << 8 | (uint16_t)msg[6], mo);
			pkg->arrstatev.store(msg[3] >> 6, mo);
			pkg->arrstategen.store((msg[4] & 0x0F) >> 2, mo);
			pkg->loadstateoutput.store((msg[3] & 0x30) >> 4, mo);

		}
		else if (msg[2] == 0x02)
		{
			pkg->code3200.store((uint16_t)msg[3] << 8, mo);
			pkg->batstatetemper.store((msg[4] & 0xF0) >> 4, mo);
			pkg->batstateoverv.store(msg[4] & 0x0F, mo);
		}
		else
		{
			return 0;
		}
		return 1;
	}
	else if (msg[1] == 0x02)
	{
		pkg->equovertemper.store(msg[4], mo);
		return 1;
	}
	else
	{
		return -1;
	}
	return -2;

}


int ParserName::control_parser(controlpkg* pkg, uint8_t* msg, uint16_t len)
{
	if (msg[1] == 0x05)
	{
		switch (msg[3])
		{
		case 0x00:
			pkg->DO1.store(msg[4] == 0 ? 0 : 1, mo);
			break;
		case 0x01:
			pkg->DO2.store(msg[4] == 0 ? 0 : 1, mo);
			break;
		case 0x02:
			pkg->DO2.store(msg[4] == 0 ? 0 : 1, mo);
			break;
		case 0x03:
			pkg->DO2.store(msg[4] == 0 ? 0 : 1, mo);
			break;
		case 0x04:
			pkg->DO2.store(msg[4] == 0 ? 0 : 1, mo);
			break;
		case 0x05:
			pkg->DO2.store(msg[4] == 0 ? 0 : 1, mo);
			break;
		default:
			break;
		}
		return 1;
	}
	else if (msg[1] == 0x02)
	{
		pkg->DO1.store((msg[3] & 1) > 0, mo);
		pkg->DO2.store((msg[3] & (1 << 1)) > 0, mo);
		pkg->DO3.store((msg[3] & (1 << 2)) > 0, mo);
		pkg->DO4.store((msg[3] & (1 << 3)) > 0, mo);
		pkg->DO5.store((msg[3] & (1 << 4)) > 0, mo);
		pkg->DO6.store((msg[3] & (1 << 5)) > 0, mo);
		return 0;
	}
	else
	{
		return -1;
	}
}