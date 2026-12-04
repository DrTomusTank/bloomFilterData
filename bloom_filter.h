#ifndef CP_BLOOM_FILTER_INCLUDED
#define CP_BLOOM_FILTER_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace CP
{

    template <typename KeyT, typename HasherT = std::hash<KeyT>>
    class bloom_filter
    {
    protected:
        std::vector<bool> mBits;
        std::size_t mHashCount;
        HasherT mHasher;

    public:
        // Defaulf Constrctor
        explicit bloom_filter(std::size_t n = 1000, double p = 0.01,
                              const HasherT &hasher = HasherT()) : mBits(calculate_bit_count(n, p), false),
                                                                   mHashCount(calculate_hash_count(n, mBits.size())), mHasher(hasher)
        {}

        // Copy constructor
        bloom_filter(const bloom_filter &other) : mBits(other.mBits),
                                                  mHashCount(other.mHashCount),
                                                  mHasher(other.mHasher)
        {}

        // Operator=
        bloom_filter &operator=(const bloom_filter &rhs)
        {
            if (this == &rhs)
            {
                return *this;
            }
            mBits = rhs.mBits;
            mHashCount = rhs.mHashCount;
            mHasher = rhs.mHasher;
            return *this;
        }

        // Add
        void add(const KeyT &key)
        {
            const auto hashes = hash_pair(key);
            std::size_t pos = hashes.first;
            const std::size_t step = hashes.second;
            const std::size_t m = mBits.size();

            for (std::size_t i = 0; i < mHashCount; ++i)
            {
                mBits[pos] = true; 
                pos = next_position(pos, step, m);
            }
        }

        // Contains
        bool contains(const KeyT &key) const
        {
            const auto hashes = hash_pair(key); 
            std::size_t pos = hashes.first;
            const std::size_t step = hashes.second;
            const std::size_t m = mBits.size();

            for (std::size_t i = 0; i < mHashCount; ++i)
            {
                if (!mBits[pos])
                    return false; 
                pos = next_position(pos, step, m);
            }
            return true; // maybe true 
        }

    protected:
        static std::size_t calculate_bit_count(std::size_t n, double p)
        {
            if (n <= 0 || !std::isfinite(p) || p <= 0.0 || p >= 1.0){
                throw std::invalid_argument("bloom_filter requires n > 0 and 0 < p < 1");
            }

            // require คือ m ขึ้นต่ำ
            const long double ln2 = std::log(2.0L);
            const long double required = std::max(2.0L, 
                                         std::ceil(-static_cast<long double>(n) * std::log(static_cast<long double>(p)) / (ln2 * ln2)));

            const std::size_t limit = std::vector<bool>().max_size();
            if (!std::isfinite(required) || required >= static_cast<long double>(limit))
            {
                throw std::length_error("bloom_filter bit count is too large");
            }
            // หา m ที่เป็น prime ที่ require <= prime <= limit
            return next_prime(static_cast<std::size_t>(required), limit);
        }

        static std::size_t calculate_hash_count(std::size_t n, std::size_t m)
        {
            // k = round((m / n) * ln(2))
            const long double k = std::round(static_cast<long double>(m) /
                                             static_cast<long double>(n) * std::log(2.0L));
            if (k < 1)
                return 1;
            return static_cast<std::size_t>(k);
        }

        static std::size_t next_prime(std::size_t number, std::size_t limit)
        {
            static const std::size_t primes[256] = {
                2ul, 3ul, 5ul, 7ul, 11ul, 13ul, 17ul, 19ul, 23ul, 29ul, 31ul,37ul, 41ul, 43ul, 47ul, 53ul, 59ul, 61ul, 67ul, 71ul, 73ul, 79ul,83ul, 89ul, 97ul, 103ul, 109ul, 113ul, 127ul, 137ul, 139ul, 149ul,157ul, 167ul, 179ul, 193ul, 199ul, 211ul, 227ul, 241ul, 257ul,277ul, 293ul, 313ul, 337ul, 359ul, 383ul, 409ul, 439ul, 467ul,
                503ul, 541ul, 577ul, 619ul, 661ul, 709ul, 761ul, 823ul, 887ul,953ul, 1031ul, 1109ul, 1193ul, 1289ul, 1381ul, 1493ul, 1613ul,1741ul, 1879ul, 2029ul, 2179ul, 2357ul, 2549ul, 2753ul, 2971ul,3209ul, 3469ul, 3739ul, 4027ul, 4349ul, 4703ul, 5087ul, 5503ul,5953ul, 6427ul, 6949ul, 7517ul, 8123ul, 8783ul, 9497ul, 10273ul,
                11113ul, 12011ul, 12983ul, 14033ul, 15173ul, 16411ul, 17749ul,19183ul, 20753ul, 22447ul, 24281ul, 26267ul, 28411ul, 30727ul,33223ul, 35933ul, 38873ul, 42043ul, 45481ul, 49201ul, 53201ul,57557ul, 62233ul, 67307ul, 72817ul, 78779ul, 85229ul, 92203ul,99733ul, 107897ul, 116731ul, 126271ul, 136607ul, 147793ul,159871ul, 172933ul, 187091ul, 202409ul, 218971ul, 236897ul,
                256279ul, 277261ul, 299951ul, 324503ul, 351061ul, 379787ul,410857ul, 444487ul, 480881ul, 520241ul, 562841ul, 608903ul,658753ul, 712697ul, 771049ul, 834181ul, 902483ul, 976369ul,1056323ul, 1142821ul, 1236397ul, 1337629ul, 1447153ul, 1565659ul,1693859ul, 1832561ul, 1982627ul, 2144977ul, 2320627ul, 2510653ul,
                2716249ul, 2938679ul, 3179303ul, 3439651ul, 3721303ul, 4026031ul,4355707ul, 4712381ul, 5098259ul, 5515729ul, 5967347ul, 6456007ul,6984629ul, 7556579ul, 8175383ul, 8844859ul, 9569143ul, 10352717ul,11200489ul, 12117689ul, 13109983ul, 14183539ul, 15345007ul,16601593ul, 17961079ul, 19431899ul, 21023161ul, 22744717ul,24607243ul, 26622317ul, 28802401ul, 31160981ul, 33712729ul,
                36473443ul, 39460231ul, 42691603ul, 46187573ul, 49969847ul, 54061849ul, 58488943ul, 63278561ul, 68460391ul, 74066549ul, 80131819ul, 86693767ul, 93793069ul, 101473717ul, 109783337ul,118773397ul, 128499677ul, 139022417ul, 150406843ul, 162723577ul, 176048909ul, 190465427ul, 206062531ul, 222936881ul, 241193053ul,
                260944219ul, 282312799ul, 305431229ul, 330442829ul, 357502601ul, 386778277ul, 418451333ul, 452718089ul, 489790921ul, 529899637ul, 573292817ul, 620239453ul, 671030513ul, 725980837ul, 785430967ul, 849749479ul, 919334987ul, 994618837ul, 1076067617ul, 1164186217ul, 1259520799ul, 1362662261ul, 1474249943ul, 1594975441ul, 1725587117ul, 1866894511ul, 2019773507ul, 2185171673ul, 
                2364114217ul, 2557710269ul, 2767159799ul, 2993761039ul, 3238918481ul, 3504151727ul, 3791104843ul, 4101556399ul,
                4294967291ul
            };
            const std::size_t *end = primes + 256;
            const std::size_t *it = std::lower_bound(primes, end, number);
            if (it == end || *it >= limit)
            {
                throw std::length_error("bloom_filter size exceeds prime table or storage limit");
            }
            return *it;
        }

        static std::uint64_t mix64(std::uint64_t x)
        {
            x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
            x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
            return x ^ (x >> 31);
        }

        std::pair<std::size_t, std::size_t> hash_pair(const KeyT &key) const
        {
            const std::size_t m = mBits.size();
            const std::uint64_t rawHash = static_cast<std::uint64_t>(mHasher(key));
            const std::uint64_t h1 = mix64(rawHash);
            const std::uint64_t h2 = mix64(h1 ^ UINT64_C(0xa0761d6478bd642f));
            const std::size_t start = static_cast<std::size_t>(h1 % m);

            // !!m เป็นจำนวนเฉพาะ >= 2: ทุก step ในช่วง 1..m-1 จะ coprime กับ m
            const std::size_t step = 1 + static_cast<std::size_t>(h2 % (m - 1));
            return {start, step};
        }

        // Kirsch-Mitzenmacher double hashing: P(key,i) = (start + i*step) mod m
        // เดินทีละ step แทนการคำนวณ start + i*step ใหม่ทุกรอบ
        static std::size_t next_position(std::size_t pos, std::size_t step,
                                         std::size_t m)
        {
            if (pos >= m - step) 
                return pos - (m - step);
            return pos + step; 
        }
    };

} // namespace CP

#endif // CP_BLOOM_FILTER_INCLUDED