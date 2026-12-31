# Change Log

All notable changes to the "vns" extension will be documented in this file.

Check [Keep a Changelog](http://keepachangelog.com/) for recommendations on how to structure this file.

## [Unreleased]

- Initial setup of the project structure.

## [1.1.0] - 2023-09-25

### Added
- Added fundamental support for the all vns syntax.

## [2.0.0] - 2023-11-20

### Added
- Added syntax highlight for branch symbol "->".

## [2.2.0] - 2024-5-21

### Added
- Added syntax highlight for variables and operations.

## [2.3.0] - 2024-9-29

### Changed
- Improve highlighting clarification and string pattern matching for specific conditions.

## [3.0.0] - 2026-12-26

### Added
- Added syntax highlight for reserved targets (null, none and head), and the wildcard in `[hide]*`.
- Added syntax highlight for variables that are used in an expression.
- Added syntax highlight for the label after `[jmp_]`.

### Changed
- Global variables (starting with @) are now highlighted as invalid, because they are removed in VNS 3.0.

### Fixed
- Fixed comments not being highlighted when they are on the same line as a dialogue.
- Fixed tags other than `[option]` being highlighted as an option.
- Fixed links being highlighted as comments.
- Fixed variables not being highlighted when they are changed by `%=`.