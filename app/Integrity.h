// Intégrité du programme, vérifiée sur place : aucune connexion, aucune écriture.
#pragma once

#include <cstdint>
#include <string>

namespace integrity {

// Empreinte d'un fichier, en hexadécimal. Vide s'il est illisible.
std::string Sha256(const std::wstring& path);

enum class Program : uint8_t {
    Unreadable,
    Damaged,   // la somme de contrôle inscrite par le compilateur ne correspond plus
    Modified,  // différent de l'empreinte de référence
    Sound,     // somme de contrôle juste, sans empreinte à comparer
    Verified,  // identique à l'empreinte de référence
};
enum class Signature : uint8_t { None, Valid, Invalid };

struct Report {
    Program program = Program::Unreadable;
    Signature signature = Signature::None;
    std::string hash;
};
// `reference` : empreinte attendue. Vide, elle est cherchée dans SHA256SUMS.txt à côté du programme.
Report Check(const std::wstring& path, std::string reference);

}  // namespace integrity
