
#include <stdio.h>
#include "cihaz_id.h"
#include <string.h>


const char cihaz_id[6] = {11,02,24,0,0,1};

void get_cihaz_id(char *id)
{
	memcpy(id,cihaz_id,6);	
	return;
}

