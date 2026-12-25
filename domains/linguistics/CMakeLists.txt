# The linguistics domain's C++: language in place and relation (ADR 0215), a field at height 0 planned in tier 1 of the README's §4.6.
# Header-only; each module a target linguistics::<module>:
#   core        faults, civil time after ISO 8601 (instants and intervals with their precision), places on WGS 84 with their
#               uncertainty and distances on physis's sphere, H3 cells
#   materials   holdings of any medium by SHA-256 (archeion's), their technical descriptors read from WAV, PNG, JPEG and UTF-8 text,
#               anchors after W3C Web Annotation and Media Fragments verified against them (to move to archeion)
#   glossing    interlinear glossed text held to the Leipzig Glossing Rules
#   languages   declared languages: phonemes and their features, orthographies, phonotactics, lexicons with etymologies, morphology,
#               syntax as a weighted context-free grammar parsed by morphe's Earley parser, generation, daughters by sound changes,
#               distances between languages and their trees
#   corpus      the corpus: a schema (a kategoria ontology in the framework's three registers), entities, items, mentions and their
#               resolutions, attestations of relations, the reading of a relation at an instant, its spans, the relational state
#   protocols   access by declared protocols and consent: a reader's view, a person's place generalised to an H3 cell
#   landscape   the languages of a place: diversity by Hill numbers with coverage (tyche's classes), spatial autocorrelation (tyche's
#               spatial), visibility against a census
#   vitality    UNESCO's nine factors as a profile, EGIDS by its decision tree
#   shift       Abrams and Strogatz's model of language shift: its fixed points and their stability, fitted to shares over time
#   dynamics    the relational dynamics of a corpus: relational event models (nomos's relational), the lives of relations (peira's
#               survival), fields of relations on H3 cells
#   linked      the corpus as RDF (W3C Web Annotation, OntoLex-Lemon, PROV-O, GeoSPARQL) on symploke, read back and compared

cmake_minimum_required(VERSION 3.20)
project(linguistics LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(LINGUISTICS_TOP_LEVEL ON)
else()
  set(LINGUISTICS_TOP_LEVEL OFF)
endif()
option(LINGUISTICS_CHECKS "Build the linguistics domain's checks" ${LINGUISTICS_TOP_LEVEL})

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SCIENCE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
function(linguistics_foundation directory target)
  if(NOT TARGET ${target})
    if(EXISTS ${SCIENCE_ROOT}/foundations/${directory}/CMakeLists.txt)
      add_subdirectory(${SCIENCE_ROOT}/foundations/${directory} ${CMAKE_BINARY_DIR}/${directory})
    else()
      message(FATAL_ERROR "the linguistics domain needs the foundation ${directory}: build it inside Noetarium")
    endif()
  endif()
endfunction()
linguistics_foundation(calx calx::verification)
linguistics_foundation(morphe morphe::formal)
linguistics_foundation(physis physis::computational_geometry)
linguistics_foundation(tyche tyche::probability)
linguistics_foundation(peira peira::survival)
linguistics_foundation(nomos nomos::relational)
linguistics_foundation(apodeixis apodeixis::kernel)
linguistics_foundation(kategoria kategoria::ontologies)
linguistics_foundation(archeion archeion::fixity)
linguistics_foundation(symploke symploke::syntax)

if(LINGUISTICS_CHECKS)
  enable_testing()
endif()

function(linguistics_module name)
  cmake_parse_arguments(ARG "" "" "LIBRARIES;CHECK_LIBRARIES" ${ARGN})
  add_library(linguistics_${name} INTERFACE)
  add_library(linguistics::${name} ALIAS linguistics_${name})
  target_include_directories(linguistics_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${name}/include)
  target_compile_features(linguistics_${name} INTERFACE cxx_std_20)
  target_link_libraries(linguistics_${name} INTERFACE ${ARG_LIBRARIES})
  if(LINGUISTICS_CHECKS)
    calx_add_check(check_linguistics_${name} SOURCES ${name}/tests/check_${name}.cpp LIBRARIES linguistics::${name} calx::random ${ARG_CHECK_LIBRARIES})
    target_compile_definitions(check_linguistics_${name} PRIVATE LINGUISTICS_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
  endif()
endfunction()

linguistics_module(core LIBRARIES physis::computational_geometry)
linguistics_module(materials LIBRARIES linguistics::core archeion::fixity symploke::syntax)
linguistics_module(glossing LIBRARIES linguistics::core)
linguistics_module(languages LIBRARIES linguistics::core linguistics::materials linguistics::glossing morphe::formal calx::random tyche::multivariate archeion::fixity)
linguistics_module(corpus LIBRARIES linguistics::materials linguistics::languages linguistics::glossing kategoria::ontologies)
linguistics_module(protocols LIBRARIES linguistics::corpus)
linguistics_module(landscape LIBRARIES linguistics::corpus tyche::classes tyche::spatial tyche::probability)
linguistics_module(vitality LIBRARIES linguistics::core)
linguistics_module(shift LIBRARIES linguistics::core calx::optimisation)
linguistics_module(dynamics LIBRARIES linguistics::corpus nomos::relational peira::survival tyche::spatial)
linguistics_module(linked LIBRARIES linguistics::corpus linguistics::protocols symploke::syntax symploke::canonical)
linguistics_module(phonetics)
