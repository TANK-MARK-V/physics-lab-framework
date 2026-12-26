#pragma once

#include "../lab.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace lab_comps {

// Имена работ хранятся внутри файлов и не участвуют в построении путей.
class LabStorage {
public:
    void CreateProject(const std::string& path);
    void OpenProject(const std::string& path);
    std::vector<std::string> ListLabs() const;

    void SaveLabConfig(const Lab& lab) const;
    Lab LoadLabConfig(const std::string& name) const;
    void RemoveLab(const std::string& name) const;
    std::string ExportLabReport(const Lab& lab) const;

    // Работа с отдельными файлами без открытия проекта.
    static void SaveLabConfig(const Lab& lab, const std::filesystem::path& path);
    static Lab LoadLabFile(const std::filesystem::path& path);
    static void ExportLabReport(const Lab& lab, const std::filesystem::path& path);

private:
    std::filesystem::path m_project_root;
    std::filesystem::path ConfigPath(const std::string& name, bool create) const;
};

using FileManager = LabStorage;

} // namespace lab_comps
