// Known-answer functional checks of the resampler, built with NORMAL flags by build.sh and run by
// test.sh. Prints one "PASS name" / "FAIL name" line per check (test.sh counts them).
#include <math.h>
#include <stdio.h>
#include <vector>
#include "CDSPResampler.h"
#include "DLL/r8bsrc.h"

using namespace r8b;

static int fails;

static void check( const char* name, bool ok, double a, double b )
{
	printf( "%s %s (%g vs %g)\n", ok ? "PASS" : "FAIL", name, a, b );
	fails += !ok;
}

// Resamples a sine of `freq` Hz (amplitude 1) src->dst, total `n` input samples in blocks;
// returns the RMS over the settled last half of the output and the total output count.
template< class R >
static void run_sine( R& rs, double src, double dst, double freq, int n,
	double& rms, long& outcnt )
{
	const int B = 1024;
	std::vector< double > in( B );
	std::vector< double > all;
	for( int p = 0; p < n; p += B )
	{
		for( int i = 0; i < B; i++ )
		{
			in[ i ] = sin( 2.0 * M_PI * freq * ( p + i ) / src );
		}
		double* o;
		const int ol = rs.process( &in[ 0 ], B, o );
		all.insert( all.end(), o, o + ol );
	}
	outcnt = (long) all.size();
	double s = 0;
	size_t h = all.size() / 2;
	for( size_t i = h; i < all.size(); i++ )
	{
		s += all[ i ] * all[ i ];
	}
	rms = sqrt( s / ( all.size() - h ));
}

int main()
{
	double rms;
	long cnt;
	const double R2 = 1.0 / sqrt( 2.0 );

	{
		CDSPResampler24 rs( 44100, 48000, 1024 );
		run_sine( rs, 44100, 48000, 1000, 1024 * 100, rms, cnt );
		check( "44.1k->48k 1kHz rms", fabs( rms - R2 ) < 1e-4, rms, R2 );
		const double e = 1024 * 100 * 48000.0 / 44100.0;
		check( "44.1k->48k output count", cnt <= e && cnt > e - 8000, (double) cnt, e );
	}
	{
		CDSPResampler16 rs( 44100, 88200, 1024 );
		run_sine( rs, 44100, 88200, 1000, 1024 * 60, rms, cnt );
		check( "2x upsample 1kHz rms", fabs( rms - R2 ) < 1e-4, rms, R2 );
		const double e = 1024 * 60 * 2.0;
		check( "2x upsample output count", cnt <= e && cnt > e - 8000, (double) cnt, e );
	}
	{
		CDSPResampler24 rs( 96000, 48000, 1024 );
		run_sine( rs, 96000, 48000, 1000, 1024 * 60, rms, cnt );
		check( "2x downsample 1kHz rms", fabs( rms - R2 ) < 5e-4, rms, R2 );
	}
	{
		CDSPResampler24 rs( 96000, 48000, 1024 );
		run_sine( rs, 96000, 48000, 30000, 1024 * 60, rms, cnt );
		check( "2x downsample 30kHz rejected", rms < 1e-5, rms, 0 );
	}
	{
		CDSPResampler16IR rs( 48000, 44100, 1024 );
		run_sine( rs, 48000, 44100, 2000, 1024 * 60, rms, cnt );
		check( "IR 48k->44.1k 2kHz rms", fabs( rms - R2 ) < 1e-3, rms, R2 );
	}
	{
		CDSPResampler rs( 44100, 96000, 1024, 2.0, 150.0, fprMinPhase );
		run_sine( rs, 44100, 96000, 1000, 1024 * 60, rms, cnt );
		check( "min-phase 44.1k->96k rms", fabs( rms - R2 ) < 1e-3, rms, R2 );
	}
	{
		CDSPResampler24 rs( 44100, 48000, 1024 );
		std::vector< double > in( 1024, 0.5 );
		double* o = 0;
		int ol = 0;
		for( int i = 0; i < 20; i++ )
		{
			ol = rs.process( &in[ 0 ], 1024, o );
		}
		check( "DC passes with unity gain", ol > 0 && fabs( o[ ol - 1 ] - 0.5 ) < 1e-6,
			ol > 0 ? o[ ol - 1 ] : -1, 0.5 );
	}
	{
		CR8BResampler rs = r8b_create( 44100, 88200, 1024, 2.0, r8brr24 );
		const int need = r8b_inlen( rs, 2000 );
		check( "r8b_inlen plausible for 2x", need > 1000 && need < 5000, need, 1000 );
		std::vector< double > in( 1024, 0.25 );
		double* o = 0;
		int ol = 0;
		long tot = 0;
		for( int i = 0; i < 40; i++ )
		{
			ol = r8b_process( rs, &in[ 0 ], 1024, o );
			tot += ol;
		}
		check( "DLL API DC gain", ol > 0 && fabs( o[ ol - 1 ] - 0.25 ) < 1e-6,
			ol > 0 ? o[ ol - 1 ] : -1, 0.25 );
		check( "DLL API 2x output count", tot <= 40 * 2048.0 && tot > 40 * 2048.0 - 8000, (double) tot,
			40 * 2048.0 );
		r8b_clear( rs );
		ol = r8b_process( rs, &in[ 0 ], 1024, o );
		check( "DLL API clear restarts latency", ol < 2048, ol, 2048 );
		r8b_delete( rs );
	}
	return fails ? 1 : 0;
}
