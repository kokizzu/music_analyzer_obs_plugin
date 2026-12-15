#pragma once

#include <cstdint>
#include <filesystem>
#include <system_error>

namespace mao {

constexpr std::uintmax_t kStandaloneDiagnosticLogLimitBytes = 2u * 1024u * 1024u;

enum class DiagnosticLogRotation {
	NotNeeded,
	Rotated,
	Failed,
};

inline DiagnosticLogRotation rotate_standalone_diagnostic_log(const char *path, std::error_code &error)
{
	error.clear();
	const std::filesystem::path active(path ? path : "");
	const std::uintmax_t size = std::filesystem::file_size(active, error);
	if (error == std::errc::no_such_file_or_directory) {
		error.clear();
		return DiagnosticLogRotation::NotNeeded;
	}
	if (error)
		return DiagnosticLogRotation::Failed;
	if (size < kStandaloneDiagnosticLogLimitBytes)
		return DiagnosticLogRotation::NotNeeded;

	std::filesystem::path backup_one = active;
	backup_one += ".1";
	std::filesystem::path backup_two = active;
	backup_two += ".2";
	std::error_code operation_error;
	const bool has_backup_one = std::filesystem::exists(backup_one, operation_error);
	if (operation_error) {
		error = operation_error;
		return DiagnosticLogRotation::Failed;
	}
	bool shifted_backup_one = false;
	if (has_backup_one) {
		std::filesystem::remove(backup_two, operation_error);
		if (operation_error) {
			error = operation_error;
			return DiagnosticLogRotation::Failed;
		}
		std::filesystem::rename(backup_one, backup_two, operation_error);
		if (operation_error) {
			error = operation_error;
			return DiagnosticLogRotation::Failed;
		}
		shifted_backup_one = true;
	}
	std::filesystem::rename(active, backup_one, operation_error);
	if (operation_error) {
		if (shifted_backup_one) {
			std::error_code restore_error;
			std::filesystem::rename(backup_two, backup_one, restore_error);
			if (restore_error)
				error = restore_error;
			else
				error = operation_error;
		} else {
			error = operation_error;
		}
		return DiagnosticLogRotation::Failed;
	}
	return DiagnosticLogRotation::Rotated;
}

} // namespace mao
