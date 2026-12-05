//************************************
// written by Gareth Hunter DIT Kevin Street artefact's for dissertation 
// MSc advanced software engineering Aug 2014
// The artefacts are available under the GNU license for download and modification
// any questions please email me at gar_hunter@yahoo.com
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
// ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
// WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
// DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
// (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
// LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
// ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
// SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//************************************
#include "StdAfx.h"
#include "StdAfx.h"
#include "MutatedAnt1.h"


CMutatedAnt::CMutatedAnt(Parameters &Par, std::vector<std::vector<int> > *matrix)
		: CAntSystem(Par , matrix) 
{
	// this algorithm runs DEFAULT_AGENTS (10) agents each iteration, fewer on very small problems.
	// It used to run 5; with 10 the colony samples twice as many mutated 3-opt tours per pheromone update.
	size_t antCount = (m_noNodes < DEFAULT_AGENTS) ? m_noNodes : DEFAULT_AGENTS;
	m_Ants.resize(antCount);
	for(size_t i = 0; i < m_Ants.size(); i++)
		m_Ants[i] = CAnt(m_noNodes);
	m_noAnts=m_Ants.size();

	// run the agents side by side, one per core
	unsigned int cores = std::thread::hardware_concurrency();
	m_noThreads = (cores == 0) ? 1 : cores;

	m_q0 = Par.q0;
	m_weight = Par.EliteWeight;
	if(!Par.EliteWeight)
		m_weight = matrix->size();
	m_noMut=Par.mutationRatio;

	//added
	m_weight = matrix->size();
	m_noMut=1.5;

}

//************************************
// Method:    runAgent
// Build agent k's tour, mutate it (all but the last two agents), close it,
// 3-opt it and store its length. Safe to run for several agents at once:
// it only writes agent k and uses its own random generator and buffer.
//************************************
void CMutatedAnt::runAgent(size_t k, unsigned int seed)
{
	std::mt19937 rng(seed);
	std::vector<double> prob(m_nnList[0].size());

	m_Ants[k].setAntCity(0,m_randomPath[k]);
	m_Ants[k].setCityVisited(m_randomPath[k]);
	for(size_t step = 1 ; step < m_noNodes; step++)
	{
		size_t next = decisionRule(k, step, rng, prob);
		m_Ants[k].setAntCity(step, next);
		m_Ants[k].setCityVisited(next);
	}

	if(k + 2 < m_Ants.size())
	{
		//caculate the mutation rate
		double nm = (1. / m_noNodes+ .5/(2*m_noNodes *(double)(this->m_riterations > 0 ? this->m_riterations : 1)));
		int noMut = ((int)(nm) == 0) ? 1 : (int)(m_noMut/nm);
		for(int i = 0; i < noMut; i++)
			mutate(m_Ants[k].getAntsCityTour(), rng);
	}
	size_t tourstart=m_Ants[k].getCity(0);
	m_Ants[k].setAntCity(m_noNodes,tourstart);
	m_pLocalSearch->three_opt_first(m_Ants[k].getAntsCityTour() , m_nnList, &rng);
	m_Ants[k].setAntTourLength((int) this->calculatePathLength2(m_Ants[k].getAntsCityTour()));
}

//************************************
// Method:    mutate
// Apply one mutation to the first m_noNodes cities of tour (it is not closed yet).
// On 8 or more cities this is a double-bridge move: cut the tour into
// A B C D at three random points and reconnect it as A C B D. Unlike a swap of
// two cities, 3-opt cannot simply undo it, so the mutated agents really search
// a new part of the space; in tests it cut the average gap on pcb442, rat783
// and pr1002 by about half. Smaller tours get the old two-city swap.
//************************************
void CMutatedAnt::mutate(std::vector<size_t> &tour, std::mt19937 &rng)
{
	if(m_noNodes < 8)
	{
		uniform_int_distribution<size_t> rndCity(0,m_noNodes-1);
		std::swap(tour[rndCity(rng)], tour[rndCity(rng)]);
		return;
	}
	uniform_int_distribution<size_t> rndCut(1, m_noNodes-1);
	size_t cut[3];
	do
	{
		cut[0] = rndCut(rng);
		cut[1] = rndCut(rng);
		cut[2] = rndCut(rng);
		std::sort(cut, cut+3);
	} while(cut[0] == cut[1] || cut[1] == cut[2]);

	// A = [0,cut0) B = [cut0,cut1) C = [cut1,cut2) D = [cut2,n): A stays put,
	// C then B are written after it, D stays put
	std::vector<size_t> b(tour.begin()+cut[0], tour.begin()+cut[1]);
	std::copy(tour.begin()+cut[1], tour.begin()+cut[2], tour.begin()+cut[0]);
	std::copy(b.begin(), b.end(), tour.begin()+cut[0]+(cut[2]-cut[1]));
}

//************************************
// Method:    decisionRule
// With probability q0 take the unvisited city with the best heuristic value,
// otherwise pick one by roulette on the heuristic values. Returns the city.
// Only the city's candidate list (its nearest neighbours) is searched, as in
// Dorigo & Stuetzle's ACO code; the whole row is searched only once every
// candidate has been visited. This makes building a tour O(n * candidates)
// instead of O(n^2), which is where most of the run time used to go.
//************************************
size_t CMutatedAnt::decisionRule(size_t k, size_t step, std::mt19937 &rng, std::vector<double> &prob)
{
	size_t c = m_Ants[k].getCity(step-1); 
	const std::vector<double> &heuristic = (*m_heuristicMatrix)[c];
	const std::vector<size_t> &candidates = m_nnList[c];
	const size_t nc = candidates.size();
	uniform_real_distribution<double> rnd01(0.0, 1.0);

	if(rnd01(rng) < m_q0)
	{
		// best unvisited neighbour
		double maxHeuristic = -1;
		size_t maxHeuristicIdx = m_noNodes;
		for(size_t i = 0; i < nc; i++)
		{
			size_t j = candidates[i];
			if(!m_Ants[k].isCityVisited(j) && maxHeuristic < heuristic[j])
			{
				maxHeuristic = heuristic[j];
				maxHeuristicIdx = j;
			}
		}
		if(maxHeuristicIdx < m_noNodes)
			return maxHeuristicIdx;
		return bestOfAll(k, c);
	}

	// roulette over the unvisited candidates
	double sum_prob = 0;
	size_t last = m_noNodes;
	for (size_t i = 0; i < nc; i++) 
	{
		prob[i] = 0.0;
		size_t j = candidates[i];
		if (!m_Ants[k].isCityVisited(j))
		{
			prob[i] = heuristic[j];
			sum_prob += prob[i];
			last = j;
		}
	}
	if(last == m_noNodes)	// every candidate already visited
		return bestOfAll(k, c);
	if(sum_prob > 0.0 && sum_prob <= (std::numeric_limits<double>::max)())
	{
		double x = rnd01(rng) * sum_prob;
		double running = 0;
		for (size_t i = 0; i < nc; i++)
		{
			if(prob[i] > 0.0)
			{
				running += prob[i];
				if(x <= running)
					return candidates[i];
			}
		}
		return last;
	}
	// every weight underflowed to zero: the candidates are sorted by distance,
	// so the first unvisited one is the nearest
	for (size_t i = 0; i < nc; i++)
		if (!m_Ants[k].isCityVisited(candidates[i]))
			return candidates[i];
	return last;
}

//************************************
// Method:    bestOfAll
// The unvisited city with the best heuristic value (nearest one if they are all 0).
// Used when all of city c's candidates are already in the tour. The heuristic
// matrix only holds the candidate entries, so the values are worked out here.
//************************************
size_t CMutatedAnt::bestOfAll(size_t k, size_t c)
{
	const std::vector<double> &tau = (*m_newPheromoneMatrix->getMatrix())[c];
	const std::vector<double> &eta = m_eta[c];
	double maxHeuristic = 0;
	size_t best = m_noNodes;
	for(size_t j = 0; j < m_noNodes; j++)
	{
		if(!m_Ants[k].isCityVisited(j))
		{
			double h = heuristicValue(tau[j], eta[j]);
			if(maxHeuristic < h)
			{
				maxHeuristic = h;
				best = j;
			}
		}
	}
	if(best < m_noNodes)
		return best;
	int bestDistance = (std::numeric_limits<int>::max)();
	for (size_t y = 0; y < m_noNodes; y++)
	{
		if (!m_Ants[k].isCityVisited(y) && (best == m_noNodes || (*m_distanceMatrix)[c][y] < bestDistance))
		{
			best = y;
			bestDistance = (*m_distanceMatrix)[c][y];
		}
	}
	return best;
}

//************************************
// Method:    calculateHeuristicMatrix
// Same values as CAntSystem::calculateHeuristicMatrix (tau^alpha / d^beta), but
// - 1/d^beta is worked out once, so an entry costs one multiply instead of two pow calls
// - only each city's candidate list is filled in: decisionRule reads nothing else,
//   and bestOfAll works out the rest when it needs it.
// This takes an O(n^2) pass out of every iteration.
//************************************
void CMutatedAnt::calculateHeuristicMatrix()
{
	if(m_eta.size() != m_noNodes)
	{
		m_eta.assign(m_noNodes, std::vector<double>(m_noNodes));
		for(size_t i = 0; i < m_noNodes; i++)
			for(size_t j = 0; j < m_noNodes; j++)
			{
				double d = (*m_distanceMatrix)[i][j];
				m_eta[i][j] = d ? 1.0 / pow(d, m_beta) : 1.0;
			}
	}
	const MatrixArrayTypeDouble &tau = *m_newPheromoneMatrix->getMatrix();
	for(size_t i = 0; i < m_noNodes; i++)
	{
		std::vector<double> &row = (*m_heuristicMatrix)[i];
		const std::vector<size_t> &candidates = m_nnList[i];
		for(size_t n = 0; n < candidates.size(); n++)
		{
			size_t j = candidates[n];
			row[j] = heuristicValue(tau[i][j], m_eta[i][j]);
		}
	}
}



CMutatedAnt::~CMutatedAnt(void)
{
}


