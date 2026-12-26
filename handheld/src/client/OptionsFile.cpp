#include "OptionsFile.h"
#include <stdio.h>
#include <string.h>

OptionsFile::OptionsFile() {
#ifdef __APPLE__
	settingsPath = "./Documents/options.txt";
#elif defined(XBOX)
	#ifdef NXDK
	settingsPath = "E:/UDATA/mcpe0061/options.txt";
	#else
	settingsPath = "options.txt";
	#endif
#elif defined(ANDROID)
	settingsPath = "options.txt";
#else
	settingsPath = "options.txt";
#endif
}

void OptionsFile::save(const StringVector& settings) {
	FILE* pFile = fopen(settingsPath.c_str(), "w");
	if(pFile != NULL) {
		for(StringVector::const_iterator it = settings.begin(); it != settings.end(); ++it) {
			fprintf(pFile, "%s\n", it->c_str());
		}
		fclose(pFile);
	}
}

StringVector OptionsFile::getOptionStrings() {
	StringVector returnVector;
#ifdef XBOX
	// (opening with "w" here wiped the settings on every start)
	FILE* pFile = fopen(settingsPath.c_str(), "r");
#else
	FILE* pFile = fopen(settingsPath.c_str(), "w");
#endif
	if(pFile != NULL) {
		char lineBuff[128];
		while(fgets(lineBuff, sizeof lineBuff, pFile)) {
			if(strlen(lineBuff) > 2)
			{
#ifdef XBOX
				// written as "key:value", read back as consecutive pairs
				std::string line(lineBuff);
				while (!line.empty() && (line[line.size()-1] == '\n' || line[line.size()-1] == '\r')) line.erase(line.size()-1);
				size_t colon = line.rfind(':');
				if (colon == std::string::npos) continue;
				returnVector.push_back(line.substr(0, colon));
				returnVector.push_back(line.substr(colon + 1));
#else
				returnVector.push_back(std::string(lineBuff));
#endif
			}
		}
		fclose(pFile);
	}
	return returnVector;
}
