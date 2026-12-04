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
	std::vector<double> prob(m_noNodes);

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
		uniform_int_distribution<size_t> rndCity(0,m_noNodes-1);
		//caculate the mutation rate
		double nm = (1. / m_noNodes+ .5/(2*m_noNodes *(double)(this->m_riterations > 0 ? this->m_riterations : 1)));
		int noMut = ((int)(nm) == 0) ? 1 : (int)(m_noMut/nm);
		for(int i = 0; i < noMut; i++)
		{
			size_t idx1 = rndCity(rng);
			size_t idx2 = rndCity(rng);
			size_t swap = m_Ants[k].getCity(idx1);
			size_t swap2 = m_Ants[k].getCity(idx2);
			m_Ants[k].setAntCity(idx2,swap);
			m_Ants[k].setAntCity(idx1,swap2);
		}
	}

	size_t tourstart=m_Ants[k].getCity(0);
	m_Ants[k].setAntCity(m_noNodes,tourstart);
	m_pLocalSearch->three_opt_first(m_Ants[k].getAntsCityTour() , m_nnList);
	m_Ants[k].setAntTourLength((int) this->calculatePathLength2(m_Ants[k].getAntsCityTour()));
}

//************************************
// Method:    decisionRule
// With probability q0 take the unvisited city with the best heuristic value,
// otherwise pick one by roulette on the heuristic values. Returns the city.
//************************************
size_t CMutatedAnt::decisionRule(size_t k, size_t step, std::mt19937 &rng, std::vector<double> &prob)
{
	size_t c = m_Ants[k].getCity(step-1); 
	const std::vector<double> &heuristic = (*m_heuristicMatrix)[c];
	uniform_real_distribution<double> rnd01(0.0, 1.0);

	if(rnd01(rng) < m_q0)
	{
		//find best neighbour
		double maxHeuristic = -1;
		size_t maxHeuristicIdx = m_noNodes;
		for(size_t j = 0; j < m_noNodes; j++)
		{
			if(!m_Ants[k].isCityVisited(j) && maxHeuristic < heuristic[j])
			{
				maxHeuristic = heuristic[j];
				maxHeuristicIdx = j;
			}
		}
		if(maxHeuristicIdx < m_noNodes)
			return maxHeuristicIdx;
	}

	// roulette over the unvisited cities
	double sum_prob = 0;
	size_t last = m_noNodes;
	for (size_t i=0; i<m_noNodes; i++) 
	{
		prob[i] = 0.0;
		if (!m_Ants[k].isCityVisited(i))
		{
			prob[i] = heuristic[i];
			sum_prob += prob[i];
			last = i;
		}
	}
	if(sum_prob > 0.0 && sum_prob <= (std::numeric_limits<double>::max)())
	{
		double x = rnd01(rng) * sum_prob;
		double running = 0;
		for (size_t i=0; i<m_noNodes; i++)
		{
			if(prob[i] > 0.0)
			{
				running += prob[i];
				if(x <= running)
					return i;
			}
		}
		return last;
	}

	// every weight underflowed to zero: take the nearest unvisited city
	size_t best = last;
	int bestDistance = (std::numeric_limits<int>::max)();
	for (size_t y = 0; y < m_noNodes; y++)
	{
		if (!m_Ants[k].isCityVisited(y) && (*m_distanceMatrix)[c][y] < bestDistance)
		{
			best = y;
			bestDistance = (*m_distanceMatrix)[c][y];
		}
	}
	return best;
}



CMutatedAnt::~CMutatedAnt(void)
{
}


