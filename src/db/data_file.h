#pragma once

#include <string>
#include <vector>

#include "db/patient.h"

struct TextImportResult {
    std::vector<Patient> patients;
    int skipped = 0;
    bool opened = false;
};

TextImportResult readPatientsFromText(const std::string& filePath);
bool writePatientsToText(const std::string& filePath, const std::vector<Patient>& patients);
