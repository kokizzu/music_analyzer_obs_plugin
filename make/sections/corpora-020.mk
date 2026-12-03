

.PHONY: commit-chord-stability
commit-chord-stability: scripts/manage_real_drum_improvement_commit.py
	python3 scripts/manage_real_drum_improvement_commit.py apply

.PHONY: push-chord-stability
push-chord-stability: scripts/manage_real_drum_improvement_commit.py
	python3 scripts/manage_real_drum_improvement_commit.py push

.PHONY: report-urmp-chord-routes-cached start-analyzer-internal-test status-analyzer-internal-test start-urmp-profile-replay status-urmp-profile-replay
report-urmp-chord-routes-cached: scripts/report_urmp_chord_routes.py
	python3 scripts/report_urmp_chord_routes.py

start-analyzer-internal-test: scripts/manage_analyzer_internal_test.py
	python3 scripts/manage_analyzer_internal_test.py start

status-analyzer-internal-test: scripts/manage_analyzer_internal_test.py
	python3 scripts/manage_analyzer_internal_test.py status

start-urmp-profile-replay: scripts/manage_urmp_profile_replay.py
	python3 scripts/manage_urmp_profile_replay.py start

status-urmp-profile-replay: scripts/manage_urmp_profile_replay.py
	python3 scripts/manage_urmp_profile_replay.py status

.PHONY: inspect-vocadito-fixtures plan-vocadito-fixtures apply-vocadito-fixtures
inspect-vocadito-fixtures: scripts/manage_vocadito_fixtures.py
	python3 scripts/manage_vocadito_fixtures.py inspect

plan-vocadito-fixtures: scripts/manage_vocadito_fixtures.py
	python3 scripts/manage_vocadito_fixtures.py plan

apply-vocadito-fixtures: scripts/manage_vocadito_fixtures.py
	python3 scripts/manage_vocadito_fixtures.py apply

.PHONY: plan-vocadito-midrange-fixtures apply-vocadito-midrange-fixtures
plan-vocadito-midrange-fixtures: scripts/prepare_vocadito_midrange_fixtures.py
	python3 scripts/prepare_vocadito_midrange_fixtures.py plan

apply-vocadito-midrange-fixtures: scripts/prepare_vocadito_midrange_fixtures.py
	python3 scripts/prepare_vocadito_midrange_fixtures.py apply

.PHONY: report-vocadito-midrange-samples test-vocadito-midrange-samples
report-vocadito-midrange-samples: build/analyzer_real_note_samples apply-vocadito-midrange-fixtures scripts/test_vocadito_midrange.py
	python3 scripts/test_vocadito_midrange.py

test-vocadito-midrange-samples: build/analyzer_real_note_samples apply-vocadito-midrange-fixtures scripts/test_vocadito_midrange.py
	python3 scripts/test_vocadito_midrange.py --verify

.PHONY: plan-vocadito-fixture-commit commit-vocadito-fixture-commit push-vocadito-fixture-commit
plan-vocadito-fixture-commit: scripts/manage_vocadito_fixture_commit.py
	python3 scripts/manage_vocadito_fixture_commit.py plan

commit-vocadito-fixture-commit: scripts/manage_vocadito_fixture_commit.py
	python3 scripts/manage_vocadito_fixture_commit.py commit

push-vocadito-fixture-commit: scripts/manage_vocadito_fixture_commit.py
	python3 scripts/manage_vocadito_fixture_commit.py push

.PHONY: plan-iowa-piano-midrange-fixtures probe-iowa-piano-midrange-fixtures apply-iowa-piano-midrange-fixtures verify-iowa-piano-midrange-fixtures
plan-iowa-piano-midrange-fixtures: scripts/prepare_iowa_piano_midrange_fixtures.py
	python3 scripts/prepare_iowa_piano_midrange_fixtures.py plan
probe-iowa-piano-midrange-fixtures: scripts/prepare_iowa_piano_midrange_fixtures.py
	python3 scripts/prepare_iowa_piano_midrange_fixtures.py probe
apply-iowa-piano-midrange-fixtures: scripts/prepare_iowa_piano_midrange_fixtures.py
	python3 scripts/prepare_iowa_piano_midrange_fixtures.py apply
verify-iowa-piano-midrange-fixtures: scripts/prepare_iowa_piano_midrange_fixtures.py
	python3 scripts/prepare_iowa_piano_midrange_fixtures.py verify
.PHONY: start-iowa-piano-midrange-fixtures status-iowa-piano-midrange-fixtures stop-iowa-piano-midrange-fixtures
start-iowa-piano-midrange-fixtures: scripts/manage_iowa_piano_fixture_download.py
	python3 scripts/manage_iowa_piano_fixture_download.py start
status-iowa-piano-midrange-fixtures: scripts/manage_iowa_piano_fixture_download.py
	python3 scripts/manage_iowa_piano_fixture_download.py status
stop-iowa-piano-midrange-fixtures: scripts/manage_iowa_piano_fixture_download.py
	python3 scripts/manage_iowa_piano_fixture_download.py stop
.PHONY: test-iowa-piano-midrange-samples
test-iowa-piano-midrange-samples: build/analyzer_real_note_samples build/iowa_piano_midrange_samples scripts/test_iowa_piano_midrange.py
	python3 scripts/test_iowa_piano_midrange.py --verify
.PHONY: report-iowa-piano-midrange-samples
report-iowa-piano-midrange-samples: build/analyzer_real_note_samples build/iowa_piano_midrange_samples scripts/test_iowa_piano_midrange.py
	python3 scripts/test_iowa_piano_midrange.py --details --attributes
.PHONY: report-iowa-piano-attributes
report-iowa-piano-attributes: report-iowa-piano-midrange-samples scripts/report_iowa_piano_attributes.py
	python3 scripts/report_iowa_piano_attributes.py
.PHONY: publish-iowa-piano-midrange-partial
publish-iowa-piano-midrange-partial: scripts/prepare_iowa_piano_midrange_fixtures.py
	python3 scripts/prepare_iowa_piano_midrange_fixtures.py publish-partial
.PHONY: plan-iowa-piano-fixture-commit commit-iowa-piano-fixture push-iowa-piano-fixture
plan-iowa-piano-fixture-commit: scripts/manage_iowa_piano_fixture_commit.py
	python3 scripts/manage_iowa_piano_fixture_commit.py plan
commit-iowa-piano-fixture: scripts/manage_iowa_piano_fixture_commit.py
	python3 scripts/manage_iowa_piano_fixture_commit.py commit
push-iowa-piano-fixture: scripts/manage_iowa_piano_fixture_commit.py
	python3 scripts/manage_iowa_piano_fixture_commit.py push

.PHONY: report-guitar-profile-search-details
report-guitar-profile-search-details: scripts/report_guitar_profile_search.py
	python3 scripts/report_guitar_profile_search.py --details
.PHONY: report-vocal-profile-search-details
report-vocal-profile-search-details: scripts/report_guitar_profile_search.py
	python3 scripts/report_guitar_profile_search.py --family vocals --details
.PHONY: report-real-note-visible-recall
report-real-note-visible-recall: scripts/report_real_note_visible_recall.py
	python3 scripts/report_real_note_visible_recall.py
.PHONY: report-real-note-visible-recall-details
report-real-note-visible-recall-details: scripts/report_real_note_visible_recall.py
	python3 scripts/report_real_note_visible_recall.py --details
.PHONY: plan-visible-recall-reporting-commit commit-visible-recall-reporting push-visible-recall-reporting
plan-visible-recall-reporting-commit: scripts/manage_visible_recall_reporting_commit.py
	python3 scripts/manage_visible_recall_reporting_commit.py plan
commit-visible-recall-reporting: scripts/manage_visible_recall_reporting_commit.py
	python3 scripts/manage_visible_recall_reporting_commit.py commit
push-visible-recall-reporting: scripts/manage_visible_recall_reporting_commit.py
	python3 scripts/manage_visible_recall_reporting_commit.py push

.PHONY: probe-medleydb-sample
probe-medleydb-sample: scripts/probe_medleydb_sample.py
	python3 scripts/probe_medleydb_sample.py
.PHONY: start-medleydb-sample-download status-medleydb-sample-download stop-medleydb-sample-download
start-medleydb-sample-download: scripts/manage_medleydb_sample_download.py
	python3 scripts/manage_medleydb_sample_download.py start
status-medleydb-sample-download: scripts/manage_medleydb_sample_download.py
	python3 scripts/manage_medleydb_sample_download.py status
stop-medleydb-sample-download: scripts/manage_medleydb_sample_download.py
	python3 scripts/manage_medleydb_sample_download.py stop
.PHONY: inspect-medleydb-sample-archive
inspect-medleydb-sample-archive: scripts/inspect_medleydb_sample_archive.py
	python3 scripts/inspect_medleydb_sample_archive.py
.PHONY: inspect-medleydb-vocal-annotations
inspect-medleydb-vocal-annotations: scripts/inspect_medleydb_vocal_annotations.py
	python3 scripts/inspect_medleydb_vocal_annotations.py
.PHONY: plan-medleydb-vocal-mix-fixtures apply-medleydb-vocal-mix-fixtures verify-medleydb-vocal-mix-fixtures
plan-medleydb-vocal-mix-fixtures: scripts/prepare_medleydb_vocal_mix_fixtures.py
	python3 scripts/prepare_medleydb_vocal_mix_fixtures.py plan
apply-medleydb-vocal-mix-fixtures: scripts/prepare_medleydb_vocal_mix_fixtures.py
	python3 scripts/prepare_medleydb_vocal_mix_fixtures.py apply
verify-medleydb-vocal-mix-fixtures: scripts/prepare_medleydb_vocal_mix_fixtures.py
	python3 scripts/prepare_medleydb_vocal_mix_fixtures.py verify
.PHONY: report-medleydb-vocal-mix test-medleydb-vocal-mix
report-medleydb-vocal-mix: build/analyzer_real_note_samples build/medleydb_vocal_mix_samples scripts/test_medleydb_vocal_mix.py
	python3 scripts/test_medleydb_vocal_mix.py
test-medleydb-vocal-mix: build/analyzer_real_note_samples build/medleydb_vocal_mix_samples scripts/test_medleydb_vocal_mix.py
	python3 scripts/test_medleydb_vocal_mix.py --verify
.PHONY: plan-medleydb-vocal-fixture-commit commit-medleydb-vocal-fixture push-medleydb-vocal-fixture
plan-medleydb-vocal-fixture-commit: scripts/manage_medleydb_vocal_fixture_commit.py
	python3 scripts/manage_medleydb_vocal_fixture_commit.py plan
commit-medleydb-vocal-fixture: scripts/manage_medleydb_vocal_fixture_commit.py
	python3 scripts/manage_medleydb_vocal_fixture_commit.py commit
