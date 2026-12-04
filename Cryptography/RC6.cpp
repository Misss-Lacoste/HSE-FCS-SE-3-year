
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

using Slovo = std::uint32_t;
using Blok = std::array<std::uint8_t, 16>;

constexpr std::size_t chisloRaundov = 20;
constexpr Slovo P32 = 0xb7e15163u;
constexpr Slovo Q32 = 0x9e3779b9u;
using Podklyuchi = std::array<Slovo, 2 * chisloRaundov + 4>;

struct Registry {
    Slovo A, B, C, D;
};

Slovo sdvigVlevo(Slovo slovo, Slovo bity) {
    bity %= 32;
    return (slovo << bity) | (slovo >> ((32 - bity) % 32));
}

Slovo sdvigVpravo(Slovo slovo, Slovo bity) {
    return sdvigVlevo(slovo, 32 - bity % 32);
}

Slovo prochitatSlovo(const Blok& blok, std::size_t nachalo) {
    Slovo slovo = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        slovo |= Slovo{blok[nachalo + i]} << (8 * i);
    }
    return slovo;
}

Registry razobratBlok(const Blok& blok) {
    return {prochitatSlovo(blok, 0), prochitatSlovo(blok, 4),
            prochitatSlovo(blok, 8), prochitatSlovo(blok, 12)};
}

Blok sobratBlok(const Registry& sostoyanie) {
    const std::array<Slovo, 4> slova{
        sostoyanie.A, sostoyanie.B, sostoyanie.C, sostoyanie.D
    };
    Blok blok{};
    for (std::size_t i = 0; i < slova.size(); ++i) {
        for (std::size_t bait = 0; bait < 4; ++bait) {
            blok[4 * i + bait] = static_cast<std::uint8_t>(slova[i] >> (8 * bait));
        }
    }
    return blok;
}

Podklyuchi podgotovitKlyuch(const Blok& klyuch) {
    std::array<Slovo, 4> L{};
    for (std::size_t i = 0; i < L.size(); ++i) {
        L[i] = prochitatSlovo(klyuch, 4 * i);
    }

    Podklyuchi S{};
    S[0] = P32;
    for (std::size_t i = 1; i < S.size(); ++i) {
        S[i] = S[i - 1] + Q32;
    }

    Slovo A = 0, B = 0;
    std::size_t i = 0, j = 0;
    for (std::size_t shag = 0; shag < 3 * S.size(); ++shag) {
        A = S[i] = sdvigVlevo(S[i] + A + B, 3);
        B = L[j] = sdvigVlevo(L[j] + A + B, A + B);
        i = (i + 1) % S.size();
        j = (j + 1) % L.size();
    }
    return S;
}

Blok zashifrovat(const Blok& blok, const Podklyuchi& S, Registry& pervyiRaund) {
    Registry sostoyanie = razobratBlok(blok);
    auto& [A, B, C, D] = sostoyanie;
    B += S[0];
    D += S[1];

    for (std::size_t raund = 1; raund <= chisloRaundov; ++raund) {
        const Slovo t = sdvigVlevo(B * (2u * B + 1u), 5);
        const Slovo u = sdvigVlevo(D * (2u * D + 1u), 5);
        A = sdvigVlevo(A ^ t, u) + S[2 * raund];
        C = sdvigVlevo(C ^ u, t) + S[2 * raund + 1];
        sostoyanie = {B, C, D, A};
        if (raund == 1) {
            pervyiRaund = sostoyanie;
        }
    }

    A += S[2 * chisloRaundov + 2];
    C += S[2 * chisloRaundov + 3];
    return sobratBlok(sostoyanie);
}

Blok rasshifrovat(const Blok& blok, const Podklyuchi& S) {
    Registry sostoyanie = razobratBlok(blok);
    auto& [A, B, C, D] = sostoyanie;
    A -= S[2 * chisloRaundov + 2];
    C -= S[2 * chisloRaundov + 3];

    for (std::size_t raund = chisloRaundov; raund > 0; --raund) {
        sostoyanie = {D, A, B, C};
        const Slovo t = sdvigVlevo(B * (2u * B + 1u), 5);
        const Slovo u = sdvigVlevo(D * (2u * D + 1u), 5);
        C = sdvigVpravo(C - S[2 * raund + 1], t) ^ u;
        A = sdvigVpravo(A - S[2 * raund], u) ^ t;
    }

    B -= S[0];
    D -= S[1];
    return sobratBlok(sostoyanie);
}

bool prochitatHex(const std::string& stroka, Blok& blok) {
    if (stroka.size() != 2 * blok.size()) {
        return false;
    }
    for (std::size_t i = 0; i < blok.size(); ++i) {
        const char* nachalo = stroka.data() + 2 * i;
        const char* konec = nachalo + 2;
        unsigned bait = 0;
        const auto [poziciya, oshibka] = std::from_chars(nachalo, konec, bait, 16);
        if (oshibka != std::errc{} || poziciya != konec) {
            return false;
        }
        blok[i] = static_cast<std::uint8_t>(bait);
    }
    return true;
}

void pokazatBlok(const char* podpis, const Blok& blok) {
    std::cout << podpis << std::hex << std::setfill('0');
    for (auto bait : blok) {
        std::cout << std::setw(2) << static_cast<unsigned>(bait);
    }
    std::cout << std::dec << '\n';
}

bool proveritPrimer(const Blok& klyuch, const Blok& ishodnyi, const char* etalon) {
    Blok ozhidaemyi{};
    if (!prochitatHex(etalon, ozhidaemyi)) {
        return false;
    }
    const auto podklyuchi = podgotovitKlyuch(klyuch);
    Registry pervyiRaund{};
    return zashifrovat(ishodnyi, podklyuchi, pervyiRaund) == ozhidaemyi
        && rasshifrovat(ozhidaemyi, podklyuchi) == ishodnyi;
}

int main(int chisloArgumentov, char* argumenty[]) {
    if (chisloArgumentov != 1 && chisloArgumentov != 3) {
        std::cerr << "Запуск: rc6 [ключ_hex блок_hex]\n";
        return 1;
    }

    Blok klyuch{}, ishodnyi{};
    const char* etalon = "524e192f4715c6231f51f6367ea43f18";
    if (!prochitatHex("0123456789abcdef0112233445566778", klyuch) ||
        !prochitatHex("02132435465768798a9bacbdcedfe0f1", ishodnyi) ||
        !proveritPrimer({}, {}, "8fc3a53656b1f778c129df4e9848a41e") ||
        !proveritPrimer(klyuch, ishodnyi, etalon)) {
        std::cerr << "Ошибка проверки по контрольным векторам RC6.\n";
        return 1;
    }
    if (chisloArgumentov == 3 &&
        (!prochitatHex(argumenty[1], klyuch) || !prochitatHex(argumenty[2], ishodnyi))) {
        std::cerr << "Ключ и блок должны содержать по 32 шестнадцатеричных символа.\n";
        return 1;
    }

    const auto podklyuchi = podgotovitKlyuch(klyuch);
    Registry pervyiRaund{};
    const Blok shifrotekst = zashifrovat(ishodnyi, podklyuchi, pervyiRaund);
    const Blok vosstanovlennyi = rasshifrovat(shifrotekst, podklyuchi);

    std::cout << "RC6-32/20/16\n";
    pokazatBlok("Ключ                ", klyuch);
    pokazatBlok("Исходный блок       ", ishodnyi);
    std::cout << "После первого раунда  " << std::hex << std::setfill('0')
              << "A=" << std::setw(8) << pervyiRaund.A
              << " B=" << std::setw(8) << pervyiRaund.B
              << " C=" << std::setw(8) << pervyiRaund.C
              << " D=" << std::setw(8) << pervyiRaund.D << std::dec << '\n';
    pokazatBlok("Шифротекст          ", shifrotekst);
    if (chisloArgumentov == 1) {
        std::cout << "Ожидаемый результат " << etalon << '\n';
    }
    pokazatBlok("Расшифрованный блок ", vosstanovlennyi);
    std::cout << "Контрольные векторы пройдены: 2 из 2.\n";
    return vosstanovlennyi == ishodnyi ? 0 : 1;
}
