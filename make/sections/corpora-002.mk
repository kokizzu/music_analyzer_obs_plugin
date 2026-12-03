IOWA_ORCHESTRA_SAMPLE_LIMIT ?= 480
IOWA_ORCHESTRA_MIN_SAMPLES ?= 240
IOWA_ORCHESTRA_MIN_BASS ?= 20
IOWA_ORCHESTRA_MIN_OTHER ?= 220
IOWA_ORCHESTRA_MAX_FAILURES ?= 16
IOWA_ORCHESTRA_SPEC_ARGS = \
	--spec "other|woodwind|iowa-flute-vib-ff|https://theremin.music.uiowa.edu/sound files/MIS Pitches - 2014/Woodwinds/Flute/Flute.vib.ff.stereo.zip" \
	--spec "other|woodwind|iowa-oboe-ff|https://theremin.music.uiowa.edu/sound files/MIS Pitches - 2014/Woodwinds/Oboe/Oboe.ff.stereo.zip" \
	--spec "other|woodwind|iowa-bb-clarinet-ff|https://theremin.music.uiowa.edu/sound files/MIS Pitches - 2014/Woodwinds/Bb Clarinet/BbClarinet.ff.stereo.zip" \
	--spec "other|brass|iowa-horn-ff|https://theremin.music.uiowa.edu/sound files/MIS Pitches - 2014/Brass/Horn/Horn.ff.stereo.zip" \
	--spec "other|brass|iowa-bb-trumpet-vib-ff|https://theremin.music.uiowa.edu/sound files/MIS Pitches - 2014/Brass/BbTrumpet/Trumpet.vib.ff.stereo.zip" \
	--spec "other|strings|iowa-violin-arco-ff-sulg|https://theremin.music.uiowa.edu/sound files/MIS Pitches - 2014/Strings/Violin/Violin.arco.ff.sulG.stereo.zip" \
	--spec "bass|bass|iowa-double-bass-pizz-ff-sule|$(IOWA_BASS_ZIP_URL)" \
	--spec "other|pitched-percussion|iowa-marimba-yarn-ff|https://theremin.music.uiowa.edu/sound files/MIS Pitches - 2014/Percussion/Marimba/Marimba.yarn.ff.stereo.zip"
IOWA_ORCHESTRA_FULL_SOURCE_DIR ?= $(REAL_SAMPLE_SOURCE_DIR)/iowa_orchestra
IOWA_ORCHESTRA_FULL_SAMPLE_DIR ?= $(BUILD_DIR)/iowa_orchestra_full_samples
IOWA_ORCHESTRA_FULL_ATTRIBUTE_TSV ?= $(BUILD_DIR)/iowa_orchestra_full_attributes.tsv
IOWA_ORCHESTRA_FULL_DETECTED_ATTRIBUTE_ROWS ?= $(BUILD_DIR)/iowa_orchestra_full_detected_attribute_rows.tsv
IOWA_ORCHESTRA_FULL_MISS_ATTRIBUTE_ROWS ?= $(BUILD_DIR)/iowa_orchestra_full_miss_attribute_rows.tsv
IOWA_ORCHESTRA_FULL_DEBUG_SAMPLE_ID ?=
IOWA_ORCHESTRA_FULL_DEBUG_ATTRIBUTE_TSV ?= $(BUILD_DIR)/iowa_orchestra_full_debug_attributes.tsv
IOWA_ORCHESTRA_FULL_SAMPLE_LIMIT ?= 720
IOWA_ORCHESTRA_FULL_MIN_SAMPLES ?= 520
IOWA_ORCHESTRA_FULL_MIN_BASS ?= 20
IOWA_ORCHESTRA_FULL_MIN_OTHER ?= 480
IOWA_ORCHESTRA_FULL_MAX_FAILURES ?= 20
IOWA_ORCHESTRA_FULL_MAX_ZIPS_PER_PAGE ?= 1
IOWA_ORCHESTRA_FULL_DOWNLOAD_TIMEOUT ?= 180
IOWA_ORCHESTRA_FULL_DOWNLOAD_RETRIES ?= 1
IOWA_ORCHESTRA_FULL_MAX_DOWNLOAD_FAILURES ?= 6
IOWA_SAX_FULL_MIX_FIXTURE_DIR ?= $(BUILD_DIR)/iowa_sax_full_mix_fixture
IOWA_SAX_FULL_MIX_ATTRIBUTE_TSV ?= $(BUILD_DIR)/iowa_sax_full_mix_attributes.tsv
IOWA_SAX_FULL_MIX_OUTPUT ?= $(BUILD_DIR)/iowa_sax_full_mix.out
IOWA_SAX_FULL_MIX_MIN_SAMPLES ?= 60
TINYSOL_SAX_FULL_MIX_FIXTURE_DIR ?= $(BUILD_DIR)/tinysol_sax_full_mix_fixture
TINYSOL_SAX_FULL_MIX_ATTRIBUTE_TSV ?= $(BUILD_DIR)/tinysol_sax_full_mix_attributes.tsv
TINYSOL_SAX_FULL_MIX_OUTPUT ?= $(BUILD_DIR)/tinysol_sax_full_mix.out
TINYSOL_SAX_FULL_MIX_MIN_SAMPLES ?= 98
TINYSOL_FLUTE_FULL_MIX_FIXTURE_DIR ?= $(BUILD_DIR)/tinysol_flute_full_mix_fixture
TINYSOL_FLUTE_FULL_MIX_ATTRIBUTE_TSV ?= $(BUILD_DIR)/tinysol_flute_full_mix_attributes.tsv
TINYSOL_FLUTE_FULL_MIX_OUTPUT ?= $(BUILD_DIR)/tinysol_flute_full_mix.out
TINYSOL_FLUTE_FULL_MIX_MIN_SAMPLES ?= 118
TINYSOL_WIND_EXACT_FIXTURE_DIR ?= $(BUILD_DIR)/tinysol_wind_exact_fixture
TINYSOL_WIND_EXACT_ATTRIBUTE_TSV ?= $(BUILD_DIR)/tinysol_wind_exact_attributes.tsv
TINYSOL_WIND_EXACT_OUTPUT ?= $(BUILD_DIR)/tinysol_wind_exact.out
TINYSOL_WIND_EXACT_MIN_SAMPLES ?= 219
REAL_A2S_SAX_SOURCE_DIR ?= $(INSTRUMENT_SAMPLE_STORE_LINK)/real_a2s_sax
REAL_A2S_SAX_ARCHIVE ?= $(REAL_A2S_SAX_SOURCE_DIR)/real_a2s_sax_dataset.tgz
REAL_A2S_SAX_ARCHIVE_URL ?= https://grfia.dlsi.ua.es/audio-to-score/real_a2s_sax_dataset.tgz
REAL_A2S_SAX_METADATA_DIR ?= $(REAL_A2S_SAX_SOURCE_DIR)/metadata
REAL_A2S_SAX_PROBE_DIR ?= $(REAL_A2S_SAX_SOURCE_DIR)/probe
REAL_A2S_SAX_SCALE_FIXTURE_DIR ?= $(BUILD_DIR)/real_a2s_tenor_scale_fixture
REAL_A2S_SAX_SCALE_ATTRIBUTE_TSV ?= $(BUILD_DIR)/real_a2s_tenor_scale_attributes.tsv
REAL_A2S_SAX_SCALE_MIDI_OFFSET ?= -12
REAL_A2S_SAX_TENOR_MAJOR_SCALE_PROBES ?= BbMajScale BMajScale CMajScale C\#MajScale DMajScale EbMajScale EMajScale FMajScale F\#MajScale GMajScale AbMajScale AMajScale
REAL_A2S_SAX_TENOR_SCALE_INPUTS = $(foreach recording,$(REAL_A2S_SAX_TENOR_MAJOR_SCALE_PROBES),--input "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/$(recording).wav" "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/$(recording).krn" 80 0.50)
REAL_A2S_SAX_TENOR_EXERCISE_INPUTS = --input "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex1.wav" "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/Ex1.krn" 80 0.34 --input "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex2.wav" "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/Ex2.krn" 80 0.50 --input "$(REAL_A2S_SAX_PROBE_DIR)/real_a2s_sax_dataset/real/tenor/Ex3.wav" "$(REAL_A2S_SAX_METADATA_DIR)/real_a2s_sax_dataset/krn/tenor/Ex3.krn" 80 0.40
REAL_A2S_SAX_SCALE_MIN_SAMPLES ?= 360
IOWA_ORCHESTRA_FULL_SPEC_ARGS = \
	--spec "bass|bass|iowa-double-bass-pizz-ff-sule|$(IOWA_BASS_ZIP_URL)"
IOWA_ORCHESTRA_FULL_PAGE_ARGS = \
	--page-spec "other|woodwind|iowa-flute-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISFlute2012.html" \
	--page-spec "other|woodwind|iowa-alto-flute-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISaltoflute2012.html" \
	--page-spec "other|woodwind|iowa-bass-flute-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBassFlute2012.html" \
	--page-spec "other|woodwind|iowa-oboe-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISOboe2012.html" \
	--page-spec "other|woodwind|iowa-eb-clarinet-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISEbClarinet2012.html" \
	--page-spec "other|woodwind|iowa-bb-clarinet-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBbClarinet2012.html" \
	--page-spec "other|woodwind|iowa-bass-clarinet-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBbBassClarinet2012.html" \
	--page-spec "other|woodwind|iowa-bassoon-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBassoon2012.html" \
	--page-spec "other|woodwind|iowa-soprano-sax-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBbSopranoSaxophone2012.html" \
	--page-spec "other|woodwind|iowa-alto-sax-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISEbAltoSaxophone2012.html" \
	--page-spec "other|brass|iowa-horn-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISHorn2012.html" \
	--page-spec "other|brass|iowa-bb-trumpet-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBbTrumpet2012.html" \
	--page-spec "other|brass|iowa-tenor-trombone-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISTenorTrombone2012.html" \
	--page-spec "other|brass|iowa-bass-trombone-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBassTrombone2012.html" \
	--page-spec "other|brass|iowa-tuba-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISTuba2012.html" \
	--page-spec "other|strings|iowa-violin-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISViolin2012.html" \
	--page-spec "other|strings|iowa-viola-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISViola2012.html" \
	--page-spec "other|strings|iowa-cello-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISCello2012.html" \
	--page-spec "bass|bass|iowa-double-bass-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISDoubleBass2012.html" \
	--page-spec "other|pitched-percussion|iowa-marimba-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISMarimba2012.html" \
	--page-spec "other|pitched-percussion|iowa-xylophone-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISxylophone2012.html" \
	--page-spec "other|pitched-percussion|iowa-vibraphone-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISVibraphone2012.html" \
	--page-spec "other|pitched-percussion|iowa-bells-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISBells2012.html" \
	--page-spec "other|pitched-percussion|iowa-crotales-page|https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISCrotales2012.html"
IDMT_BASS_LINES_URL ?= https://zenodo.org/api/records/7544099/files/IDMT-SMT-BASS-SINGLE-TRACKS.zip/content
IDMT_BASS_LINES_SOURCE_DIR ?= $(REAL_SAMPLE_SOURCE_DIR)/idmt_bass_lines
IDMT_BASS_LINES_ARCHIVE ?= $(IDMT_BASS_LINES_SOURCE_DIR)/IDMT-SMT-BASS-SINGLE-TRACKS.zip
IDMT_BASS_LINES_SAMPLE_DIR ?= $(BUILD_DIR)/idmt_bass_lines_samples
IDMT_BASS_LINES_ATTRIBUTE_TSV ?= $(BUILD_DIR)/idmt_bass_lines_attributes.tsv
IDMT_BASS_LINES_DETECTED_ATTRIBUTE_ROWS ?= $(BUILD_DIR)/idmt_bass_lines_detected_attribute_rows.tsv
IDMT_BASS_LINES_MISS_ATTRIBUTE_ROWS ?= $(BUILD_DIR)/idmt_bass_lines_miss_attribute_rows.tsv
IDMT_BASS_LINES_TEMPO_METADATA ?= $(BUILD_DIR)/idmt_bass_lines_tempo_metadata.tsv
IDMT_BASS_LINES_SAMPLE_LIMIT ?= 0
IDMT_BASS_LINES_MIN_BASS ?= 600
IDMT_BASS_LINES_MAX_FAILURES ?= 0
IDMT_BASS_LINES_EXPRESSIONS ?= NO
IDMT_BASS_LINES_MIN_NOTE_DURATION ?= 0.18
IDMT_GUITAR_URL ?= https://zenodo.org/api/records/7544110/files/IDMT-SMT-GUITAR_V2.zip/content
IDMT_GUITAR_SOURCE_DIR ?= $(REAL_SAMPLE_SOURCE_DIR)/idmt_guitar
